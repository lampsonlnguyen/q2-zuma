/* Native Zuma prototype: original level art and track read directly from IPG. */
#include "ps.h"
#include "ro.h"
#include <stdlib.h>
#include <string.h>
#define MAX_PATH 4096
#define MAX_BALL 96
typedef struct {float x,y;} P;
static P path[MAX_PATH],frog;
static int pn;
static uint32_t bg[VIEW_W*VIEW_H];
static unsigned seed=1234567;
static unsigned random_color(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed%5;}
static int le16s(const uint8_t *p){unsigned v=p[0]|((unsigned)p[1]<<8);return v>=32768?(int)v-65536:(int)v;}
/* Original PCM effects converted once to the unsigned mono format of the
 * Challenger Deep mixer. Keep sample storage alive until all channels stop. */
enum { FIRE, SWAP, CLICK, MATCH, CLEAR, BUTTON, WARNING, EFFECT_COUNT };
static Sound effects[EFFECT_COUNT];
static unsigned le16(const uint8_t *p){return p[0]|((unsigned)p[1]<<8);}
static unsigned le32(const uint8_t *p){return le16(p)|(le16(p+2)<<16);}
static int pcm16(const uint8_t *p){unsigned v=le16(p);return v>=32768?(int)v-65536:(int)v;}
static void load_effects(Zip *z){
 static const char *names[]={
 "audio/zuma_fireball1.wav","audio/zuma_ballswap.wav","audio/zuma_ballclick1.wav",
 "audio/zuma_ballsdestroyed1.wav","audio/zuma_endoflevelpop1.wav",
 "audio/zuma_button1.wav","audio/zuma_warning1.wav"};
 for(int i=0;i<EFFECT_COUNT;i++){
  unsigned n=0;uint8_t *p=zip_read(z,names[i],&n);
  if(!p)continue;
  unsigned rate=0,ch=0,bytes=0;const uint8_t *samples=0;
  if(n>=12&&!memcmp(p,"RIFF",4)&&!memcmp(p+8,"WAVE",4)){
   for(unsigned off=12;off<=n&&n-off>=8;){
    unsigned len=le32(p+off+4);
    if(len>n-off-8)break;
    const uint8_t *q=p+off+8;
    if(!memcmp(p+off,"fmt ",4)&&len>=16&&le16(q)==1&&le16(q+14)==16){
     ch=le16(q+2);rate=le32(q+4);
    }else if(!memcmp(p+off,"data",4)){samples=q;bytes=len;}
    off+=8+len;
    if(len&1){if(off==n)break;off++;}
   }
  }
  if(samples&&(ch==1||ch==2)&&rate>=8000&&rate<=48000){
   unsigned frames=bytes/(2*ch);
   /* Mixer uses 16.16 positions; cap to 65535 samples. */
   if(frames>0&&frames<=65535){
    uint8_t *mono=malloc(frames);
    if(mono){
     for(unsigned j=0;j<frames;j++){
      int v=pcm16(samples+j*2*ch);
      if(ch==2)v=(v+pcm16(samples+j*4+2))/2;
      mono[j]=(uint8_t)((v+32768)/256);
     }
     effects[i]=(Sound){mono,frames,rate};
    }
   }
  }
  free(p);
 }
}
static void effect(int i){if(effects[i].data)snd_play(&effects[i],200,0,0);}
static void release_effects(void){
 snd_stop_all();
 for(int i=0;i<EFFECT_COUNT;i++){free((void *)effects[i].data);effects[i]=(Sound){0};}
}
static int title_screen(Zip *z){
 unsigned n=0;uint8_t *p=zip_read(z,"zuma_title.ro",&n);Resource r;
 if(p&&ro_get(p,n,"aPLN",1,&r)&&r.size==532+320*240*2){
  fill(0);
  for(int y=0;y<240;y++)for(int x=0;x<320;x++){
   const uint8_t *s=r.data+532+2*(y*320+x);
   unsigned v=((unsigned)s[0]<<8)|s[1];
   fb[(y+40)*VIEW_W+x+27]=(((v>>12)&15)*17<<16)|(((v>>8)&15)*17<<8)|(((v>>4)&15)*17);
  }
  present(fb);
 }else message("ZUMA","Centre to start. Back to exit.");
 free(p);
 while(!quit_asked()){
  int k,a,b,c;
  if(next_event(&k,&a,&b,&c)&&k=='k'&&a){
   if(b==K_RETURN)return 0;
   if(b==K_CENTRE){effect(BUTTON);return 1;}
  }
  sleep_us(20000);
 }
 return 0;
}
static int load(Zip *z,int level){
 static const unsigned ids[]={3512,3518,3508};
 unsigned n,m,w,h;uint32_t pal[256];const uint8_t *pix;Resource art,track,center;
 uint8_t *a=zip_read(z,"zuma_levels_0a.ro",&n),*g=zip_read(z,"zuma_game.ro",&m);
 int ok=0;
 if(!a||!g)logf_("Level %d: missing archive member",level+1);
 else if(!ro_get(a,n,"aPLN",(unsigned)level+1,&art))logf_("Level %d: background resource missing",level+1);
 else if(!ro_plane(art,&w,&h,pal,&pix))logf_("Level %d: invalid background (%u bytes)",level+1,art.size);
 else if(w!=306||h!=221)logf_("Level %d: unexpected dimensions %u x %u",level+1,w,h);
 else if(!ro_get(g,m,"aLLL",ids[level],&track))logf_("Level %d: path %u missing",level+1,ids[level]);
 else if(!ro_get(g,m,"aLLL",ids[level]+51,&center))logf_("Level %d: metadata %u missing",level+1,ids[level]+51);
 else if(center.size<4||track.size<8||track.size%4)logf_("Level %d: invalid metadata/path sizes %u/%u",level+1,center.size,track.size);
 else {ok=1;logf_("Level %d: background %u x %u, path %u bytes, metadata %u bytes",level+1,w,h,track.size,center.size);}
 if(ok){
  memset(bg,0,sizeof bg);
  for(int y=0;y<265;y++)for(int x=0;x<367;x++)bg[(y+43)*VIEW_W+x+4]=pal[pix[(y*221/265)*306+x*306/367]];
  frog=(P){le16s(center.data)*1.2f+4,le16s(center.data+2)*1.2f+43};
  pn=0;
  for(unsigned i=0;i+7<track.size;i+=4){
   P p={le16s(track.data+i)*3.6f/256+4,le16s(track.data+i+2)*3.6f/256+43};
   P q={le16s(track.data+i+4)*3.6f/256+4,le16s(track.data+i+6)*3.6f/256+43};
   float dx=q.x-p.x,dy=q.y-p.y;
   int steps=(int)(fsqrt(dx*dx+dy*dy)+0.5f);
   if(steps>12){logf_("Level %d: path discontinuity at byte %u",level+1,i);ok=0;break;}
   for(int j=0;j<steps&&pn<MAX_PATH;j++)path[pn++]=(P){p.x+dx*j/steps,p.y+dy*j/steps};
  }
  if(pn<300){logf_("Level %d: path too short (%d)",level+1,pn);ok=0;}
  if(ok)logf_("Level %d: loaded %d path samples",level+1,pn);
 }
 free(a);free(g);return ok;
}
static P pos(float d){return path[clampi((int)d,0,pn-1)];}
static uint32_t marble_frames[5][10][17*17];
static int marble_ready;
static uint32_t frog_art[52*52],skull_art[44*44];
static int frog_ready,skull_ready;
static void load_marbles(Zip *z){
 unsigned n=0,w,h;uint8_t *p=zip_read(z,"zuma_game.ro",&n);Resource bank;
 static const unsigned base[]={100,125,200,150,175};
 marble_ready=p&&ro_get(p,n,"aBST",9,&bank);
 for(unsigned c=0;c<5&&marble_ready;c++)for(unsigned f=0;f<10;f++)
  if(!ro_sprite(bank,base[c]+f,marble_frames[c][f],17*17,&w,&h)||w!=17||h!=17){marble_ready=0;break;}
 frog_ready=p&&ro_get(p,n,"aBST",11,&bank)&&ro_sprite(bank,347,frog_art,52*52,&w,&h)&&w==52&&h==52;
 skull_ready=p&&ro_get(p,n,"aBST",5,&bank)&&ro_sprite(bank,419,skull_art,44*44,&w,&h)&&w==44&&h==44;
 free(p);
 logf_("Original frog: %s; skull: %s",frog_ready?"loaded":"unavailable",skull_ready?"loaded":"unavailable");
 logf_("Original marble frames: %s",marble_ready?"loaded":"unavailable");
}
static unsigned roll_frame;
static void marble(int x,int y,int c){
 if(!marble_ready)return;
 const uint32_t *src=marble_frames[c][roll_frame%10];
 for(int yy=0;yy<20;yy++)for(int xx=0;xx<20;xx++){
  uint32_t v=src[(yy*17/20)*17+xx*17/20];
  unsigned alpha=v>>24;
  if(alpha)rect(x+xx-10,y+yy-10,1,1,v,(int)(alpha+(alpha==255)));
 }
}
/* Inverse-map the original sprite around its centre. Source mouth faces down. */
static void rotated_art(const uint32_t *src,int size,int cx,int cy,float angle){
 float cs=fcos(angle),sn=fsin(angle);
 int radius=size*9/10;
 for(int y=-radius;y<=radius;y++)for(int x=-radius;x<=radius;x++){
  int sx=(int)((cs*x+sn*y)/1.2f+size*0.5f);
  int sy=(int)((-sn*x+cs*y)/1.2f+size*0.5f);
  if(sx<0||sy<0||sx>=size||sy>=size)continue;
  uint32_t v=src[sy*size+sx];unsigned alpha=v>>24;
  if(alpha)rect(cx+x,cy+y,1,1,v,(int)(alpha+(alpha==255)));
 }
}
static void wait_key(void){while(!quit_asked()){int k,a,b,c;if(next_event(&k,&a,&b,&c)&&k=='k'&&a&&(b==K_RETURN||b==K_CENTRE))return;sleep_us(20000);}}
int game_main(void){
 Zip *z=zip_open("Zuma 1.0.ipg");
 if(!z){message("ZUMA","Put Zuma 1.0.ipg inside the .zuma folder.");wait_key();return 1;}
 load_marbles(z);
 if(!marble_ready||!frog_ready||!skull_ready){message("ZUMA","Original gameplay graphics could not be loaded. See zuma.log.");wait_key();zip_close(z);return 1;}
 load_effects(z);
 if(!title_screen(z)){release_effects();zip_close(z);return 0;}
 for(int level=0;level<3&&!quit_asked();level++){
  if(!load(z,level)){message("ZUMA","Unsupported level resources. See zuma.log.");wait_key();release_effects();zip_close(z);return 1;}
  unsigned char balls[MAX_BALL];int count=14,remaining=40,loaded=(int)random_color(),next=(int)random_color(),shot=0,sc=0,paused=0;
  float head=280,angle=0;P projectile={0,0},vel={0,0};
  for(int i=0;i<count;i++)balls[i]=(unsigned char)random_color();
  uint64_t last=now_us();
  while(!quit_asked()){
   int k,a,b,c;
   while(next_event(&k,&a,&b,&c)){
    if(k=='w')angle-=a*TAU/200;
    if(k=='k'&&a){
     if(b==K_RETURN){if(paused){release_effects();zip_close(z);return 0;}paused=1;}
     if(b==K_PLAY)paused=!paused;
     if(b==K_PREV||b==K_NEXT){int t=loaded;loaded=next;next=t;effect(SWAP);}
     if(b==K_CENTRE){if(paused)paused=0;else if(!shot){shot=1;projectile=frog;vel=(P){fcos(angle)*260,fsin(angle)*260};sc=loaded;loaded=next;next=(int)random_color();effect(FIRE);}}
    }
    if(k=='t'&&a=='d')angle=fatan2(c-frog.y,b-frog.x);
   }
   angle=wrap_pi(angle);
   uint64_t now=now_us();
   uint64_t elapsed=now>=last?now-last:0;
   unsigned us=elapsed>50000u?50000u:(unsigned)elapsed;
   float dt=(float)us/1000000.0f;
   last=now;
   if(!paused){
    head+=dt*26;
    if(remaining&&count<MAX_BALL&&head-count*20>=20){balls[count++]=(unsigned char)random_color();remaining--;}
    if(count&&head>=pn){effect(WARNING);message("ZUMA","Game over. Centre to exit.");wait_key();release_effects();zip_close(z);return 0;}
    if(shot){
     projectile.x+=vel.x*dt;projectile.y+=vel.y*dt;
     if(projectile.x<4||projectile.x>=371||projectile.y<43||projectile.y>=308)shot=0;
     for(int i=0;shot&&i<count;i++){
      P p=pos(head-i*20);float dx=p.x-projectile.x,dy=p.y-projectile.y;
      if(dx*dx+dy*dy>400)continue;
      shot=0;if(count==MAX_BALL)break;
      memmove(balls+i+1,balls+i,(unsigned)(count-i));balls[i]=(unsigned char)sc;count++;effect(CLICK);
      int lo=i,hi=i;while(lo&&balls[lo-1]==sc)lo--;while(hi+1<count&&balls[hi+1]==sc)hi++;
      if(hi-lo>=2){effect(MATCH);int n=hi-lo+1;memmove(balls+lo,balls+hi+1,(unsigned)(count-hi-1));count-=n;head=clampf(head-n*20,20,MAX_PATH);}
     }
    }
    if(!count){if(!remaining){effect(CLEAR);break;}head=20;balls[count++]=(unsigned char)random_color();remaining--;}
   }
   roll_frame=(unsigned)(head/2);
   memcpy(fb,bg,sizeof bg);
   P end=pos(pn-1);
   rotated_art(skull_art,44,(int)end.x,(int)end.y,0);
   for(int i=count-1;i>=0;i--){P p=pos(head-i*20);marble((int)p.x,(int)p.y,balls[i]);}
   int fx=(int)frog.x,fy=(int)frog.y;
   rotated_art(frog_art,52,fx,fy,angle-PI/2);
   marble(fx+(int)(fcos(angle)*19),fy+(int)(fsin(angle)*19),loaded);
   marble(fx-(int)(fcos(angle)*19),fy-(int)(fsin(angle)*19),next);
   if(shot)marble((int)projectile.x,(int)projectile.y,sc);
   if(paused)darken(120);
   present(fb);sleep_us(25000);
  }
 }
 release_effects();zip_close(z);return 0;
}
