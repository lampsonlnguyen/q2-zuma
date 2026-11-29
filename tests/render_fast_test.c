#include "render_fast.h"
#include <assert.h>
#include <string.h>
#define W 375
#define H 320
#define STRIDE 328
static uint32_t input[W*H],expected[W*STRIDE],actual[W*STRIDE];
static void check(int w,int h,unsigned stride){
 memset(expected,0x5a,sizeof expected);memset(actual,0x5a,sizeof actual);
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)input[y*w+x]=(unsigned)(x*0x127f+y*0x80101);
 for(int x=0;x<w;x++)for(int y=0;y<h;y++)expected[x*stride+h-1-y]=input[y*w+x]|0xff000000u;
 render_rotate(actual,stride,input,w,h);
 assert(!memcmp(actual,expected,sizeof actual));
}
int main(void){
 check(W,H,H);check(W,H,STRIDE);check(13,17,21);check(1,1,1);
 uint32_t src[17*17],out[20*20];
 for(unsigned i=0;i<17*17;i++)src[i]=i*0x10101u;
 render_scale(out,20,20,src,17,17);
 for(int y=0;y<20;y++)for(int x=0;x<20;x++)assert(out[y*20+x]==src[(y*17/20)*17+x*17/20]);
 uint32_t canvas[8*6],small[3*2]={1,2,3,4,5,6};
 memset(canvas,0x5a,sizeof canvas);
 render_place(canvas,8,6,small,3,2,2,1);
 for(int y=0;y<6;y++)for(int x=0;x<8;x++)
  assert(canvas[y*8+x]==(y>=1&&y<3&&x>=2&&x<5?small[(y-1)*3+x-2]:0));
 /* Check every pair of channel values independently, including carry
  * between lanes and preserved destination alpha. */
 for(unsigned a=0;a<256;a++)for(unsigned b=0;b<256;b++){
  unsigned sum=a+b>255?255:a+b;
  assert(render_add_rgb(0xaa000000u|(a*0x010101u),b*0x010101u)==(0xaa000000u|sum*0x010101u));
  assert(render_add_rgb(0x55000000u|(a<<16)|(b<<8)|a,(b<<16)|(a<<8))==(0x55000000u|(sum<<16)|(sum<<8)|a));
 }
 assert(render_elapsed(10,100)==90);
 assert(render_elapsed(10,9)==1000000);
 assert(render_elapsed(10,1000010)==1000000);
 return 0;
}
