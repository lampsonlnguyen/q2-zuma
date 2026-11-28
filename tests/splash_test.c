#include "splash.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static uint8_t data[16+320*216*2];
static uint32_t pixels[375*320];
int main(void){
 const uint8_t header[]={0x40,1,0,0,216,0,0,0,128,2,0,0,'5','6','5','L'};
 memcpy(data,header,16);
 data[16]=0;data[17]=0xf8;
 data[18]=0xe0;data[19]=7;
 data[sizeof data-2]=31;
 assert(splash_draw(data,sizeof data,pixels,375,320));
 assert(pixels[54*375+11]==0xff0000);
 assert(pixels[54*375+13]==0x00ff00);
 assert(pixels[291*375+362]==0x0000ff);
 assert(pixels[53*375+11]==0&&pixels[292*375+362]==0);
 assert(!splash_draw(data,sizeof data-1,pixels,375,320));
 assert(!splash_draw(data,sizeof data,pixels,320,240));
 data[12]='x';
 assert(!splash_draw(data,sizeof data,pixels,375,320));
 puts("LCD5 splash tests passed");
 return 0;
}
