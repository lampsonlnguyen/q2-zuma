/* The .ipg is a zip. Its central directory is read once; a member is read and, if deflated,
 * inflated into memory when the game asks for it, so the 35 MB file is never held whole.
 *
 * inflate_raw is a raw-deflate decoder after zlib's puff (Mark Adler's reference decoder):
 * stored, fixed and dynamic blocks, every length and distance checked against the buffers. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "ps.h"

/* ---------------------------------------------------------------------------------------------
 * Inflate */

#define MAXBITS 15
#define MAXLCODES 286
#define MAXDCODES 30
#define MAXCODES (MAXLCODES + MAXDCODES)
#define FIXLCODES 288

typedef struct {
    const uint8_t *in;
    unsigned inlen, incnt;
    uint8_t *out;
    unsigned outlen, outcnt;
    int bitbuf, bitcnt;
    int err;
} St;

typedef struct {
    short *count, *symbol;
} Huff;

static int bits(St *s, int need) {
    long val = s->bitbuf;
    while (s->bitcnt < need) {
        if (s->incnt == s->inlen) {
            s->err = 1;
            return 0;
        }
        val |= (long)s->in[s->incnt++] << s->bitcnt;
        s->bitcnt += 8;
    }
    s->bitbuf = (int)(val >> need);
    s->bitcnt -= need;
    return (int)(val & ((1L << need) - 1));
}

static int stored(St *s) {
    s->bitbuf = 0, s->bitcnt = 0;
    if (s->incnt + 4 > s->inlen) return 2;
    unsigned len = s->in[s->incnt] | s->in[s->incnt + 1] << 8;
    unsigned nlen = s->in[s->incnt + 2] | s->in[s->incnt + 3] << 8;
    s->incnt += 4;
    if (len != (~nlen & 0xffff)) return -2;
    if (s->incnt + len > s->inlen) return 2;
    if (s->outcnt + len > s->outlen) return 1;
    memcpy(s->out + s->outcnt, s->in + s->incnt, len);
    s->outcnt += len, s->incnt += len;
    return 0;
}

static int decode(St *s, const Huff *h) {
    int code = 0, first = 0, index = 0;
    for (int len = 1; len <= MAXBITS; len++) {
        code |= bits(s, 1);
        if (s->err) return -10;
        int count = h->count[len];
        if (code - count < first) return h->symbol[index + (code - first)];
        index += count;
        first += count;
        first <<= 1;
        code <<= 1;
    }
    return -10;
}

static int construct(Huff *h, const short *length, int n) {
    short offs[MAXBITS + 1];
    for (int len = 0; len <= MAXBITS; len++) h->count[len] = 0;
    for (int symbol = 0; symbol < n; symbol++) h->count[length[symbol]]++;
    if (h->count[0] == n) return 0;
    int left = 1;
    for (int len = 1; len <= MAXBITS; len++) {
        left <<= 1;
        left -= h->count[len];
        if (left < 0) return left;
    }
    offs[1] = 0;
    for (int len = 1; len < MAXBITS; len++) offs[len + 1] = (short)(offs[len] + h->count[len]);
    for (int symbol = 0; symbol < n; symbol++)
        if (length[symbol] != 0) h->symbol[offs[length[symbol]]++] = (short)symbol;
    return left;
}

static int codes(St *s, const Huff *lencode, const Huff *distcode) {
    static const short lens[29] = { 3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                    31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
    static const short lext[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const short dists[30] = { 1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
                                     193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    static const short dext[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
    int symbol;
    do {
        symbol = decode(s, lencode);
        if (symbol < 0) return symbol;
        if (symbol < 256) {
            if (s->outcnt == s->outlen) return 1;
            s->out[s->outcnt++] = (uint8_t)symbol;
        } else if (symbol > 256) {
            symbol -= 257;
            if (symbol >= 29) return -10;
            int len = lens[symbol] + bits(s, lext[symbol]);
            symbol = decode(s, distcode);
            if (symbol < 0) return symbol;
            if (symbol >= 30) return -10;
            unsigned dist = (unsigned)(dists[symbol] + bits(s, dext[symbol]));
            if (s->err) return 2;
            if (dist > s->outcnt) return -11;
            if (s->outcnt + (unsigned)len > s->outlen) return 1;
            uint8_t *o = s->out + s->outcnt;
            for (int i = 0; i < len; i++) o[i] = o[i - (int)dist];
            s->outcnt += (unsigned)len;
        }
    } while (symbol != 256);
    return 0;
}

static int fixed(St *s) {
    /* Local tables: the audio decode worker and game thread may inflate
     * their own ZIP handles concurrently. Include reserved codes 30/31
     * in the canonical tree; codes() rejects their use. */
    short lencnt[MAXBITS + 1], lensym[FIXLCODES];
    short distcnt[MAXBITS + 1], distsym[32], lengths[FIXLCODES];
    Huff lencode = {lencnt, lensym}, distcode = {distcnt, distsym};
    int symbol = 0;
    for (; symbol < 144; symbol++) lengths[symbol] = 8;
    for (; symbol < 256; symbol++) lengths[symbol] = 9;
    for (; symbol < 280; symbol++) lengths[symbol] = 7;
    for (; symbol < FIXLCODES; symbol++) lengths[symbol] = 8;
    construct(&lencode, lengths, FIXLCODES);
    for (symbol = 0; symbol < 32; symbol++) lengths[symbol] = 5;
    construct(&distcode, lengths, 32);
    return codes(s, &lencode, &distcode);
}

static int dynamic(St *s) {
    static const short order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
    short lengths[MAXCODES];
    short lencnt[MAXBITS + 1], lensym[MAXLCODES];
    short distcnt[MAXBITS + 1], distsym[MAXDCODES];
    Huff lencode = { lencnt, lensym }, distcode = { distcnt, distsym };
    int nlen = bits(s, 5) + 257, ndist = bits(s, 5) + 1, ncode = bits(s, 4) + 4;
    if (s->err) return 2;
    if (nlen > MAXLCODES || ndist > MAXDCODES) return -3;
    int index = 0;
    for (; index < ncode; index++) lengths[order[index]] = (short)bits(s, 3);
    for (; index < 19; index++) lengths[order[index]] = 0;
    if (s->err) return 2;
    if (construct(&lencode, lengths, 19) != 0) return -4;
    index = 0;
    while (index < nlen + ndist) {
        int symbol = decode(s, &lencode);
        if (symbol < 0) return symbol;
        if (symbol < 16) lengths[index++] = (short)symbol;
        else {
            int len = 0;
            if (symbol == 16) {
                if (index == 0) return -5;
                len = lengths[index - 1];
                symbol = 3 + bits(s, 2);
            } else if (symbol == 17) symbol = 3 + bits(s, 3);
            else symbol = 11 + bits(s, 7);
            if (s->err) return 2;
            if (index + symbol > nlen + ndist) return -6;
            while (symbol--) lengths[index++] = (short)len;
        }
    }
    if (lengths[256] == 0) return -9;
    int err = construct(&lencode, lengths, nlen);
    if (err && (err < 0 || nlen != lencode.count[0] + lencode.count[1])) return -7;
    err = construct(&distcode, lengths + nlen, ndist);
    if (err && (err < 0 || ndist != distcode.count[0] + distcode.count[1])) return -8;
    return codes(s, &lencode, &distcode);
}

int inflate_raw(const uint8_t *in, unsigned inlen, uint8_t *out, unsigned outlen) {
    St s = { in, inlen, 0, out, outlen, 0, 0, 0, 0 };
    int last, err;
    do {
        last = bits(&s, 1);
        int type = bits(&s, 2);
        if (s.err) return 2;
        err = type == 0 ? stored(&s) : type == 1 ? fixed(&s) : type == 2 ? dynamic(&s) : -1;
        if (err) return err;
    } while (!last);
    return s.outcnt == outlen ? 0 : 3;
}

/* ---------------------------------------------------------------------------------------------
 * The zip's directory */

typedef struct {
    char name[96];
    unsigned method, flags, csize, usize, local, crc;
} Entry;

struct Zip {
    FILE *f;
    int n;
    unsigned directory;
    Entry *e;
};

static unsigned u16(const uint8_t *p) { return p[0] | p[1] << 8; }
static unsigned u32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }

/* Bounds fit the Q2's 32-bit long/size_t and 128 MiB RAM.
 * The supplied archive has 88 members, largest < 4 MiB. */
enum { ZIP_MAX_FILE = 256*1024*1024, ZIP_MAX_MEMBER = 16*1024*1024,
       ZIP_MAX_DIRECTORY = 1024*1024, ZIP_MAX_ENTRIES = 4096 };
Zip *zip_open(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    uint8_t *t = 0, *d = 0;
    Zip *z = 0;
    if (fseek(f, 0, SEEK_END)) goto fail;
    long size = ftell(f);
    if (size < 22 || size > ZIP_MAX_FILE) goto fail;
    long tail = size < 65557 ? size : 65557;
    t = malloc((size_t)tail);
    if (!t || fseek(f, size-tail, SEEK_SET) || fread(t,1,(size_t)tail,f)!=(size_t)tail) goto fail;
    long at = -1;
    for (long i=tail-22;i>=0;i--)
        if (u32(t+i)==0x06054b50u && u16(t+i+20)==(unsigned)(tail-i-22)){
            at=i;break;
        }
    if (at<0) goto fail;
    unsigned count=u16(t+at+10), dsize=u32(t+at+12), doff=u32(t+at+16);
    unsigned eocd=(unsigned)(size-tail+at);
    if (u16(t+at+4)||u16(t+at+6)||u16(t+at+8)!=count||
        count>ZIP_MAX_ENTRIES||dsize>ZIP_MAX_DIRECTORY||doff>eocd||
        dsize>eocd-doff||count>dsize/46) goto fail;
    d=malloc(dsize?dsize:1);
    if (!d||fseek(f,(long)doff,SEEK_SET)||fread(d,1,dsize,f)!=dsize) goto fail;
    z=calloc(1,sizeof *z);
    if (!z) goto fail;
    z->e=calloc(count?count:1,sizeof *z->e);
    if (!z->e) goto fail;
    z->f=f;z->directory=doff;
    unsigned p=0;
    for (unsigned i=0;i<count;i++){
        if (dsize-p<46||u32(d+p)!=0x02014b50u) goto fail;
        unsigned nl=u16(d+p+28),xl=u16(d+p+30),cl=u16(d+p+32);
        unsigned len=46+nl+xl+cl;
        if (len>dsize-p||u16(d+p+34)) goto fail;
        Entry *e=&z->e[z->n];
        e->flags=u16(d+p+8);e->method=u16(d+p+10);e->crc=u32(d+p+16);
        e->csize=u32(d+p+20);e->usize=u32(d+p+24);e->local=u32(d+p+42);
        if (e->local>doff||doff-e->local<30) goto fail;
        if (nl&&nl<sizeof e->name&&!memchr(d+p+46,0,nl)){
            memcpy(e->name,d+p+46,nl);e->name[nl]=0;z->n++;
        }
        p+=len;
    }
    if(p!=dsize)goto fail;
    free(t);free(d);return z;
fail:
    free(t);free(d);
    if(z){free(z->e);free(z);}
    fclose(f);return 0;
}

void zip_close(Zip *z) {
    if (!z) return;
    fclose(z->f);
    free(z->e);
    free(z);
}

static const Entry *find(Zip *z, const char *name) {
    for (int i = 0; i < z->n; ++i)
        if (!strcmp(z->e[i].name, name)) return &z->e[i];
    for (int i = 0; i < z->n; ++i) /* the iPod's file system took names in any case */
        if (!strcasecmp(z->e[i].name, name)) return &z->e[i];
    return 0;
}

int zip_has(Zip *z, const char *name) { return z && find(z, name) != 0; }

static unsigned member_crc(const uint8_t *data,unsigned size){
    /* Per-call table avoids mutable shared initialization. */
    unsigned table[256];
    for(unsigned i=0;i<256;i++){
        unsigned v=i;
        for(int j=0;j<8;j++)v=(v>>1)^((v&1)?0xedb88320u:0);
        table[i]=v;
    }
    unsigned crc=0xffffffffu;
    for(unsigned i=0;i<size;i++)crc=(crc>>8)^table[(crc^data[i])&255];
    return crc^0xffffffffu;
}

uint8_t *zip_read(Zip *z,const char *name,unsigned *size){
    if(size)*size=0;
    const Entry *e=z?find(z,name):0;
    if(!e||(e->method!=0&&e->method!=8)||(e->flags&0x2041u)||
       e->csize>ZIP_MAX_MEMBER||e->usize>ZIP_MAX_MEMBER||
       (e->method==0&&e->csize!=e->usize)){
        logf_("zip: %s missing or unsupported member",name);return 0;
    }
    uint8_t h[30];
    if(fseek(z->f,(long)e->local,SEEK_SET)||fread(h,1,30,z->f)!=30||
       u32(h)!=0x04034b50u||u16(h+6)!=e->flags||u16(h+8)!=e->method)return 0;
    if(!(e->flags&8u)&&(u32(h+14)!=e->crc||u32(h+18)!=e->csize||u32(h+22)!=e->usize))return 0;
    unsigned nl=u16(h+26),extra=u16(h+28);
    unsigned skip=30+nl+extra;
    if(skip>z->directory-e->local)return 0;
    unsigned data=e->local+skip;
    if(e->csize>z->directory-data)return 0;
    char local[96];
    if(nl!=strlen(e->name)||nl>=sizeof local||fread(local,1,nl,z->f)!=nl||memcmp(local,e->name,nl))return 0;
    uint8_t *u=malloc(e->usize?e->usize:1);
    if(!u)return 0;
    if(fseek(z->f,(long)data,SEEK_SET)){free(u);return 0;}
    int err=0;
    if(e->method==0){
        if(fread(u,1,e->usize,z->f)!=e->usize)err=1;
    }else{
        uint8_t *c=malloc(e->csize?e->csize:1);
        if(!c||fread(c,1,e->csize,z->f)!=e->csize)err=1;
        else err=inflate_raw(c,e->csize,u,e->usize);
        free(c);
    }
    if(err||member_crc(u,e->usize)!=e->crc){
        logf_("zip: %s: corrupt member (inflate or CRC)",name);free(u);return 0;
    }
    if(size)*size=e->usize;
    return u;
}
