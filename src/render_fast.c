#include "render_fast.h"
#include <string.h>

void render_rotate(uint32_t *dst,unsigned stride,const uint32_t *src,int w,int h){
 /* 8x8 blocks fit in a small L1 cache. Read neighboring source pixels
  * and write neighboring destination pixels inside the same block. */
 enum { TILE=8 };
 for(int x0=0;x0<w;x0+=TILE)for(int y0=0;y0<h;y0+=TILE){
  int nx=w-x0<TILE?w-x0:TILE,ny=h-y0<TILE?h-y0:TILE;
  uint32_t tile[TILE][TILE];
  for(int y=0;y<ny;y++){
   const uint32_t *in=src+(y0+y)*w+x0;
   for(int x=0;x<nx;x++)tile[x][y]=in[x]|0xff000000u;
  }
  for(int x=0;x<nx;x++){
   uint32_t *out=dst+(unsigned)(x0+x)*stride+(h-1-y0);
   for(int y=0;y<ny;y++)out[-y]=tile[x][y];
  }
 }
}
void render_scale(uint32_t *dst,int dw,int dh,const uint32_t *src,int w,int h){
 for(int y=0;y<dh;y++){
  const uint32_t *row=src+(y*h/dh)*w;
  for(int x=0;x<dw;x++)dst[y*dw+x]=row[x*w/dw];
 }
}
unsigned render_elapsed(uint64_t start,uint64_t end){
 return end>=start&&end-start<1000000u?(unsigned)(end-start):1000000u;
}

void render_place(uint32_t *dst,int dw,int dh,const uint32_t *src,int w,int h,int x,int y){
 if(w<=0||h<=0||x<0||y<0||w>dw-x||h>dh-y)return;
 memset(dst,0,(unsigned)(y*dw)*sizeof *dst);
 for(int row=0;row<h;row++){
  uint32_t *out=dst+(y+row)*dw;
  memset(out,0,(unsigned)x*sizeof *out);
  memcpy(out+x,src+row*w,(unsigned)w*sizeof *out);
  memset(out+x+w,0,(unsigned)(dw-x-w)*sizeof *out);
 }
 memset(dst+(y+h)*dw,0,(unsigned)((dh-y-h)*dw)*sizeof *dst);
}
uint32_t render_add_rgb(uint32_t dst,uint32_t src){
 /* Sum packed channels in independent lanes with one carry bit per
  * channel, saturating each lane separately. */
 unsigned rb=(dst&0xff00ffu)+(src&0xff00ffu);
 unsigned g=(dst&0xff00u)+(src&0xff00u);
 if(rb&0x100u)rb|=0xffu;
 if(rb&0x1000000u)rb|=0xff0000u;
 if(g&0x10000u)g|=0xff00u;
 return (dst&0xff000000u)|(rb&0xff00ffu)|(g&0xff00u);
}
