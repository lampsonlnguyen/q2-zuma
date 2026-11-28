#include "ro.h"
#include <assert.h>
#include <string.h>
int main(void){
 uint8_t b[90]={0};Resource r;
 assert(!ro_get(b,sizeof b,"aPLN",1,&r));
 memcpy(b+60,"RESOpRES",8);b[77]=1;memcpy(b+78,"aPLN",4);b[83]=1;b[87]=88;
 assert(ro_get(b,sizeof b,"aPLN",1,&r)&&r.size==2);
 b[87]=91;assert(!ro_get(b,sizeof b,"aPLN",1,&r));
 uint8_t plane[534]={0};uint32_t pal[256];const uint8_t *pixels;unsigned w,h;
 plane[1]=20;plane[11]=2;plane[13]=1;plane[17]=8;
 plane[22]=0x3f;plane[23]=0x12;plane[24]=0x6f;plane[25]=0x45;
 plane[532]=1;plane[533]=2;
 assert(ro_plane((Resource){plane,sizeof plane},&w,&h,pal,&pixels));
 assert(w==2&&h==1&&pal[pixels[0]]==0xff112233u&&pal[pixels[1]]==0xff445566u);
 assert(!ro_plane((Resource){plane,sizeof plane-1},&w,&h,pal,&pixels));
 uint8_t bank[546]={0};uint32_t px;
 bank[1]=16;bank[11]=1;bank[12]=16;bank[529]=7;bank[531]=1;bank[533]=1;
 bank[534]=1;bank[537]=2;bank[539]=2;bank[541]=1;bank[542]=0x37;bank[543]=0x12;
 assert(ro_sprite((Resource){bank,544},7,&px,1,&w,&h)&&w==1&&h==1&&px==0x77112233u);
 assert(!ro_sprite((Resource){bank,543},7,&px,1,&w,&h));
 bank[12]=8;bank[18]=0x37;bank[19]=0x12;bank[539]=1;bank[542]=1;
 assert(ro_sprite((Resource){bank,543},7,&px,1,&w,&h)&&px==0x77112233u);
 assert(ro_sprite_menu((Resource){bank,543},7,&px,1,&w,&h)&&px==0x77112233u);
 return 0;
}
