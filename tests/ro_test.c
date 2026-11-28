#include "ro.h"
#include <assert.h>
#include <string.h>
int main(void){uint8_t b[90]={0};Resource r;
 assert(!ro_get(b,sizeof b,"aPLN",1,&r));
 memcpy(b+60,"RESOpRES",8);b[77]=1;memcpy(b+78,"aPLN",4);b[83]=1;b[87]=88;
 assert(ro_get(b,sizeof b,"aPLN",1,&r)&&r.size==2);
 b[87]=91;assert(!ro_get(b,sizeof b,"aPLN",1,&r));uint8_t bank[546]={0};uint32_t px;unsigned w,h; bank[1]=16;bank[11]=1;bank[12]=16;bank[529]=7;bank[531]=1;bank[533]=1;bank[534]=1;bank[537]=2;bank[539]=2;bank[541]=1;bank[542]=0xfF;bank[543]=0x12;assert(ro_sprite((Resource){bank,544},7,&px,1,&w,&h)&&w==1&&h==1&&px==0xffff1122u);assert(!ro_sprite((Resource){bank,543},7,&px,1,&w,&h));bank[12]=8;bank[13]=0;bank[16+2]=0xf1;bank[16+3]=0x2f;bank[539]=1;bank[542]=1;assert(ro_sprite((Resource){bank,543},7,&px,1,&w,&h)&&px==0xffff1122u);bank[18]=0x2f;bank[19]=0xf1;assert(ro_sprite_menu((Resource){bank,543},7,&px,1,&w,&h)&&px==0xffff1122u);return 0;}
