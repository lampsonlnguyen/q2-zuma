/* Challenger Deep's platform layer: the Shanling Q2 under Q2 Pod, as a card game.
 *
 * Q2 Pod (github.com/DiamondBond/q2-pod, docs/internals.md "Card games") forks this binary from
 * Library -> Games when /mnt/mmc/.zuma/q2app holds game=1. While it runs, demo stops painting
 * and the game owns the screen and input:
 *
 *   screen  /dev/fb0: the portrait panel, 320 x 375, 32 bpp, red at bit 16, two pages (320 x 750
 *           virtual). The UI's view is landscape, 375 x 320, the panel turned anticlockwise, so a
 *           view pixel (X, Y) is the panel's row X, column 319 - Y. Frames go to the hidden page,
 *           then FBIOPAN_DISPLAY, as q2video, demo and the other card games do.
 *   input   text datagrams on /tmp/q2-zuma.input.sock: "k d CODE" / "k u CODE", "t d|m|u X Y" (in
 *           the view's 375 x 320 px) and "w N" (the wheel's raw travel, 200 a turn, rising
 *           anticlockwise). Return held 700 ms is Q2 Pod's: it TERMs the game.
 *   sound   audio=1: Q2 Pod stops the music and passes the output as argv[1] (and off the jack the
 *           volume as argv[2]); sound.c plays to it. Play/Pause and Previous/Next come here. */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#include "ps.h"
#include "say.h"
#include "render_fast.h"
#include "pad.h"

#define VERSION "1.3.0"
#define APP_DIR "/mnt/mmc/.zuma"
#define INPUT_SOCK "/tmp/q2-zuma.input.sock"
#define LOG_FILE "zuma.log"
#define FB_W 320 /* the portrait panel */
#define FB_H 375
#define MIN_AVAIL_MB 24 /* less free than this and it doesn't try */

#define FBIOGET_VSCREENINFO 0x4600
#define FBIOGET_FSCREENINFO 0x4602
#define FBIOPAN_DISPLAY 0x4606

uint64_t now_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)(t.tv_nsec / 1000);
}

void sleep_us(unsigned us) { usleep(us); }

void logf_(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stdout, fmt, ap);
    va_end(ap);
    fputc('\n', stdout);
}

static char dir[256];
const char *app_dir(void) { return dir; }

static volatile sig_atomic_t quit_flag;
int quit_asked(void) { return quit_flag; }
static void on_term(int sig) {
    (void)sig;
    quit_flag = 1;
}

/* ---------------------------------------------------------------------------------------------
 * Screen */

static struct {
    int fd;
    unsigned var[40], fix[17]; /* fb_var_screeninfo, fb_fix_screeninfo */
    unsigned char *mem;
    unsigned line;     /* bytes a panel row */
    unsigned y0, back; /* demo's page when we started, the page we draw next */
    int open;
} fbd = { .fd = -1 };

static int fb_open(void) {
    fbd.fd = open("/dev/fb0", O_RDWR | O_CLOEXEC);
    if (fbd.fd < 0 || ioctl(fbd.fd, FBIOGET_VSCREENINFO, fbd.var) || ioctl(fbd.fd, FBIOGET_FSCREENINFO, fbd.fix))
        return 0;
    fbd.line = fbd.fix[11];
    /* the Q2's panel, or nothing: xres, yres, yres_virtual, bpp, red's offset */
    if (fbd.var[0] != FB_W || fbd.var[1] != FB_H || fbd.var[3] < 2 * FB_H || fbd.var[6] != 32 ||
        fbd.var[8] != 16 || fbd.line < FB_W * 4 || fbd.line % 4 || 2 * FB_H * fbd.line > fbd.fix[5])
        return 0;
    fbd.mem = mmap(0, fbd.fix[5], PROT_READ | PROT_WRITE, MAP_SHARED, fbd.fd, 0);
    if (fbd.mem == MAP_FAILED) return 0;
    fbd.y0 = fbd.var[5];
    fbd.back = fbd.y0 ? 0 : FB_H;
    fbd.open = 1;
    return 1;
}

/* view (X, Y) is panel row X, column 319 - Y: each panel row is one view column, written in order */
void present(const uint32_t *frame) {
    if (!fbd.open) return;
    unsigned char *page = fbd.mem + fbd.back * fbd.line;
    render_rotate((uint32_t *)page, fbd.line / sizeof(uint32_t), frame, VIEW_W, VIEW_H);
    fbd.var[5] = fbd.back;
    ioctl(fbd.fd, FBIOPAN_DISPLAY, fbd.var);
    fbd.back = fbd.back ? 0 : FB_H;
}

static void fb_close(void) {
    if (!fbd.open) return;
    if (fbd.var[5] != fbd.y0) fbd.var[5] = fbd.y0, ioctl(fbd.fd, FBIOPAN_DISPLAY, fbd.var);
    fbd.open = 0; /* demo repaints the whole screen once we have gone */
}

/* ---------------------------------------------------------------------------------------------
 * Messages: a 5 x 7 font, for errors and the start-up screen, before the game's fonts load. */

static const char glyph_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:;!?'-/()_\"=+%";
static const unsigned char glyphs[][7] = {
    { 14, 17, 17, 31, 17, 17, 17 }, { 30, 17, 17, 30, 17, 17, 30 }, { 14, 17, 16, 16, 16, 17, 14 },
    { 30, 17, 17, 17, 17, 17, 30 }, { 31, 16, 16, 30, 16, 16, 31 }, { 31, 16, 16, 30, 16, 16, 16 },
    { 14, 17, 16, 23, 17, 17, 15 }, { 17, 17, 17, 31, 17, 17, 17 }, { 14, 4, 4, 4, 4, 4, 14 },
    { 7, 2, 2, 2, 2, 18, 12 },      { 17, 18, 20, 24, 20, 18, 17 }, { 16, 16, 16, 16, 16, 16, 31 },
    { 17, 27, 21, 21, 17, 17, 17 }, { 17, 17, 25, 21, 19, 17, 17 }, { 14, 17, 17, 17, 17, 17, 14 },
    { 30, 17, 17, 30, 16, 16, 16 }, { 14, 17, 17, 17, 21, 18, 13 }, { 30, 17, 17, 30, 20, 18, 17 },
    { 15, 16, 16, 14, 1, 1, 30 },   { 31, 4, 4, 4, 4, 4, 4 },       { 17, 17, 17, 17, 17, 17, 14 },
    { 17, 17, 17, 17, 17, 10, 4 },  { 17, 17, 17, 21, 21, 21, 10 }, { 17, 17, 10, 4, 10, 17, 17 },
    { 17, 17, 10, 4, 4, 4, 4 },     { 31, 1, 2, 4, 8, 16, 31 },     { 14, 17, 19, 21, 25, 17, 14 },
    { 4, 12, 4, 4, 4, 4, 14 },      { 14, 17, 1, 2, 4, 8, 31 },     { 31, 2, 4, 2, 1, 17, 14 },
    { 2, 6, 10, 18, 31, 2, 2 },     { 31, 16, 30, 1, 1, 17, 14 },   { 6, 8, 16, 30, 17, 17, 14 },
    { 31, 1, 2, 4, 8, 8, 8 },       { 14, 17, 17, 14, 17, 17, 14 }, { 14, 17, 17, 15, 1, 2, 12 },
    { 0, 0, 0, 0, 0, 12, 12 },      { 0, 0, 0, 0, 12, 4, 8 },       { 0, 12, 12, 0, 12, 12, 0 },
    { 0, 12, 12, 0, 12, 4, 8 },     { 4, 4, 4, 4, 4, 0, 4 },        { 14, 17, 1, 2, 4, 0, 4 },
    { 4, 4, 8, 0, 0, 0, 0 },        { 0, 0, 0, 31, 0, 0, 0 },       { 1, 1, 2, 4, 8, 16, 16 },
    { 2, 4, 8, 8, 8, 4, 2 },        { 8, 4, 2, 2, 2, 4, 8 },        { 0, 0, 0, 0, 0, 0, 31 },
    { 10, 10, 0, 0, 0, 0, 0 },      { 0, 0, 31, 0, 31, 0, 0 },      { 0, 4, 4, 31, 4, 4, 0 },
    { 24, 25, 2, 4, 8, 19, 3 },
};

static void draw_char(unsigned *dst, int x, int y, char ch, unsigned colour) {
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    const char *at = strchr(glyph_chars, ch);
    if (!at || !ch) return;
    const unsigned char *g = glyphs[at - glyph_chars];
    for (int r = 0; r < 7; ++r)
        for (int c = 0; c < 5; ++c)
            if (g[r] >> (4 - c) & 1 && x + c >= 0 && x + c < VIEW_W && y + r >= 0 && y + r < VIEW_H)
                dst[(y + r) * VIEW_W + x + c] = colour;
}

/* Draw a readable scaled label on the game's own themed framebuffer. */
void ui_label(const char *s,int cx,int y,int scale,uint32_t color){
 int x=cx-(int)strlen(s)*6*scale/2;
 for(;*s;s++,x+=6*scale){
  char ch=*s;if(ch>='a'&&ch<='z')ch=(char)(ch-'a'+'A');
  const char *at=strchr(glyph_chars,ch);if(!at)continue;
  const unsigned char *g=glyphs[at-glyph_chars];
  for(int row=0;row<7;row++)for(int col=0;col<5;col++)if(g[row]>>(4-col)&1){
   rect(x+col*scale+1,y+row*scale+1,scale,scale,0x100b07,256);
   rect(x+col*scale,y+row*scale,scale,scale,color,256);
  }
 }
}

/* title, then body word-wrapped, onto a black view-sized frame, clear of the corners */
static void text_frame(unsigned *dst, const char *title, const char *body) {
    enum { X0 = 40, COLS = (VIEW_W - 2 * X0) / 6, LINE = 10 };
    memset(dst, 0, VIEW_W * VIEW_H * 4);
    int y = 40;
    for (int i = 0; title[i] && i < COLS; ++i) draw_char(dst, X0 + 6 * i, y, title[i], 0xffff6ab4u);
    y += 2 * LINE;
    const char *p = body;
    while (*p && y < VIEW_H - 40) {
        while (*p == ' ') ++p;
        int n = 0, cut = -1;
        while (p[n] && p[n] != '\n' && n < COLS) {
            if (p[n] == ' ') cut = n;
            ++n;
        }
        if (p[n] && p[n] != '\n' && cut > 0) n = cut;
        for (int i = 0; i < n; ++i) draw_char(dst, X0 + 6 * i, y, p[i], 0xffd0d0d8u);
        p += n;
        if (*p == '\n') ++p;
        y += LINE;
    }
}

void message(const char *title, const char *body) {
    static uint32_t frame[VIEW_W * VIEW_H];
    text_frame((unsigned *)frame, q2l_on() ? "" : title, q2l_on() ? "" : body);
    say(frame, VIEW_W, VIEW_H, title, VIEW_W / 2, 110, 20, 330, 0xff6ab4, 0xffffffff);
    say(frame, VIEW_W, VIEW_H, body, VIEW_W / 2, 150, 15, 350, 0xd0d0d8, 0xffffffff);
    present(frame);
    present(frame); /* both pages */
}

/* ---------------------------------------------------------------------------------------------
 * Input */

static int sock = -1, pad_sock = -1;
#define PAD_SOCK "/tmp/q2-devices.pad"
static Pad pad;
static unsigned physical_burst;
/* Return a single validated datagram; malformed reports never change state. */
static int pad_read(void){
    char msg[96];
    if(pad_sock<0)return 0;
    ssize_t n=recv(pad_sock,msg,sizeof msg,MSG_DONTWAIT);
    if(n<=0)return 0;
    if(n>=(ssize_t)sizeof msg)return 1;
    for(ssize_t j=0;j<n;j++)if(!msg[j])return 1;
    msg[n]=0;
    pad_report(&pad,msg,now_us());
    return 1;
}
void input_game(int game){
    if(pad.game==!!game)return;
    /* Consume queued old-scene reports as state only, before switching.
     * This keeps held buttons latched and discards their stale actions. */
    for(int i=0;i<32&&pad_read();i++){}
    pad_mode(&pad,game);
    physical_burst=0;
}
static int pad_event(int *kind,int *a,int *b,int *c){
    PadEvent e;
    /* Drain pending edges before reading another report; bound malformed or
     * unchanged traffic, and prioritize physical Q2 input in next_event. */
    if(pad.index>=pad.count){
        pad.count=pad.index=0;
        for(int i=0;i<16&&pad_read();i++)if(pad.count)break;
    }
    if(!pad_next(&pad,now_us(),&e))return 0;
    *kind=e.kind;*a=e.a;*b=e.b;*c=e.c;return 1;
}

int next_event(int *kind, int *a, int *b, int *c) {
    char m[64], ch = 0;
    ssize_t n;
    /* Physical controls normally win, but sustained wheel traffic must
     * not starve gamepad edges. Bound malformed physical traffic too. */
    if(physical_burst>=8){
        physical_burst=0;
        if(pad_event(kind,a,b,c))return 1;
    }
    for(int i=0; sock>=0&&i<16&&(n=recv(sock,m,sizeof m-1,MSG_DONTWAIT))>0;i++) {
        m[n] = 0;
        int x = 0, y = 0;
        if (sscanf(m, "k %c %d", &ch, &x) == 2 && (ch == 'd' || ch == 'u')) {
            *kind = 'k', *a = ch == 'd', *b = x, *c = 0;
            physical_burst++;return 1;
        }
        if (sscanf(m, "t %c %d %d", &ch, &x, &y) == 3 && (ch == 'd' || ch == 'm' || ch == 'u')) {
            *kind = 't', *a = ch, *b = x, *c = y;
            physical_burst++;return 1;
        }
        if (sscanf(m, "w %d", &x) == 1) {
            *kind = 'w', *a = x, *b = *c = 0;
            physical_burst++;return 1;
        }
    }
    physical_burst=0;
    return pad_event(kind,a,b,c);
}

static int input_open(void) {
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof addr);
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, INPUT_SOCK);
    sock = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    unlink(INPUT_SOCK);
    return sock >= 0 && !bind(sock, (const struct sockaddr *)&addr, sizeof addr);
}

/* Only one foreground card game runs at a time. Remove a stale socket
 * left by a terminated game; the normal exit unlinks only our own socket. */
static void pad_open(void){
    struct sockaddr_un addr;
    memset(&addr,0,sizeof addr);
    addr.sun_family=AF_UNIX;
    strcpy(addr.sun_path,PAD_SOCK);
    pad_sock=socket(AF_UNIX,SOCK_DGRAM|SOCK_CLOEXEC,0);
    if(pad_sock<0)return;
    unlink(PAD_SOCK);
    if(bind(pad_sock,(const struct sockaddr *)&addr,sizeof addr)){
        close(pad_sock);pad_sock=-1;
        logf_("Bluetooth controller socket unavailable; Q2 controls remain active");
    }else logf_("Q2 Devices controller socket ready: %s",PAD_SOCK);
}

/* ---------------------------------------------------------------------------------------------
 * Start and end */

static void cleanup(void) {
    snd_shutdown();
    fb_close();
    if (sock >= 0) close(sock), sock = -1, unlink(INPUT_SOCK);
    if (pad_sock >= 0) close(pad_sock), pad_sock = -1, unlink(PAD_SOCK);
}

/* /proc/meminfo's MemAvailable in KB; -1 unknown */
static long mem_available_kb(void) {
    FILE *f = fopen("/proc/meminfo", "r");
    char line[96];
    long kb = -1;
    while (f && fgets(line, sizeof line, f))
        if (sscanf(line, "MemAvailable: %ld", &kb) == 1) break;
    if (f) fclose(f);
    return kb;
}

int main(int argc, char **argv) {
    signal(SIGTERM, on_term);
    signal(SIGINT, on_term);
    signal(SIGHUP, on_term);
    signal(SIGPIPE, SIG_IGN);

    snprintf(dir, sizeof dir, "%s", argv[0]);
    char *slash = strrchr(dir, '/');
    if (slash) *slash = 0;
    else if (getenv("Q2_APP_DIR") && *getenv("Q2_APP_DIR"))   /* Q2 Pod 2.x: .<id> or .q2/apps/<id> */
        snprintf(dir, sizeof dir, "%s", getenv("Q2_APP_DIR"));
    else snprintf(dir, sizeof dir, "%s", APP_DIR);
    chdir(dir);
    if (freopen(LOG_FILE, "w", stdout)) setvbuf(stdout, 0, _IONBF, 0);
    if (freopen(LOG_FILE, "a", stderr)) setvbuf(stderr, 0, _IONBF, 0);
    printf("zuma %s: started in %s, sound %s %s\n", VERSION, dir, argc > 1 ? argv[1] : "-",
           argc > 2 ? argv[2] : "-");

    say_init();
    if (!fb_open()) {
        fprintf(stderr, "No Q2 framebuffer: fd %d, %u x %u, virtual %u, %u bpp, red at %u, line %u, "
                        "%u bytes (errno %d)\n", fbd.fd, fbd.var[0], fbd.var[1], fbd.var[3], fbd.var[6],
                fbd.var[8], fbd.fix[11], fbd.fix[5], errno);
        return 1;
    }
    if (!input_open()) fprintf(stderr, "No input socket at %s (errno %d)\n", INPUT_SOCK, errno);
    /* If memory runs out, the kernel should end the game, never Q2 Pod (demo) */
    FILE *oom = fopen("/proc/self/oom_score_adj", "w");
    if (oom) fputs("1000", oom), fclose(oom);
    long avail = mem_available_kb();
    printf("MemAvailable: %ld KB\n", avail);
    if (avail >= 0 && avail < MIN_AVAIL_MB * 1024) {
        char body[320];
        snprintf(body, sizeof body, "The game needs about %d MB of free memory and only %ld MB is free now.\n\n"
                 "Stop other card apps (Streaming) and try again.", MIN_AVAIL_MB, avail / 1024);
        message("NOT ENOUGH MEMORY", q2l_on() ? "Close other apps and try again." : body);
        for (int i = 0; i < 600 && !quit_flag; ++i) usleep(50000);
        cleanup();
        return 0;
    }
    uint32_t *black = calloc(VIEW_W * VIEW_H, 4); /* both pages black until the game's picture */
    if (black) present(black), present(black), free(black);
    snd_start(argc > 1 ? argv[1] : 0, argc > 2 ? argv[2] : 0);

    pad_open();
    uint64_t t0 = now_us();
    int status = game_main();
    printf("Ended after %llu s\n", (unsigned long long)((now_us() - t0) / 1000000));
    cleanup();
    return status;
}
