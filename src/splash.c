#include "splash.h"
#include <string.h>
static unsigned le32(const uint8_t *p){
 return (unsigned)p[0]|((unsigned)p[1]<<8)|((unsigned)p[2]<<16)|((unsigned)p[3]<<24);
}
int splash_draw(const uint8_t *data,unsigned size,uint32_t *out,unsigned width,unsigned height){
 if(!data||!out||size!=16+320*216*2||width!=375||height!=320)return 0;
 if(le32(data)!=320||le32(data+4)!=216||le32(data+8)!=640||memcmp(data+12,"565L",4))return 0;
 memset(out,0,width*height*sizeof(*out));
 /* 320x240 logical iPod display, with 24 pixels reserved above the image.
  * Center the complete 4:3 canvas in the Q2's 375x320 landscape view. */
 for(unsigned y=0;y<238;y++)for(unsigned x=0;x<352;x++){
  const uint8_t *p=data+16+2*((y*216/238)*320+x*320/352);
  unsigned v=(unsigned)p[0]|((unsigned)p[1]<<8);
  unsigned r=v>>11,g=(v>>5)&63,b=v&31;
  out[(54+y)*width+11+x]=((r<<3|r>>2)<<16)|((g<<2|g>>4)<<8)|(b<<3|b>>2);
 }
 return 1;
}
