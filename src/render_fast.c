#include "render_fast.h"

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
