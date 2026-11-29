#include "frog.h"
#include <assert.h>
#include <math.h>
int main(void){
 uint32_t base[]={0xff0000ff,0xff0000ff,0xff0000ff,0};
 uint32_t patch[]={0,0xffff0000,0x80ff0000,0x80112233};
 frog_compose(patch,base,patch,4);
 assert(patch[0]==base[0]&&patch[1]==0xffff0000);
 assert(patch[2]==0xff80007f&&patch[3]==0x80112233);
 assert(frog_pose(0,0,FROG_POSES)==FROG_TONGUE);
 assert(frog_pose(0.08f,0,FROG_POSES)==FROG_LIP);
 assert(frog_pose(1,10000,FROG_POSES)==FROG_HALF);
 assert(frog_pose(1,50000,FROG_POSES)==FROG_BLINK);
 assert(frog_pose(1,110000,FROG_POSES)==FROG_HALF);
 assert(frog_pose(1,300000,FROG_POSES)==FROG_IDLE);
 assert(frog_pose(0,0,1)==FROG_IDLE);
 assert(!frog_mouth_loaded(0.05f)&&frog_mouth_loaded(0.1f));
 ChainPoint p=frog_muzzle((ChainPoint){100,50},0,1);
 assert(p.x==100&&p.y==69);
 assert(fabsf(frog_guide_hit(p,(ChainPoint){0,1},(ChainPoint){100,109},100)-20)<0.001f);
 assert(frog_guide_hit(p,(ChainPoint){0,1},(ChainPoint){150,109},100)==100);
 assert(frog_guide_hit(p,(ChainPoint){0,1},p,100)==0);
 return 0;
}
