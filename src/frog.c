#include "frog.h"
void frog_compose(uint32_t *out,const uint32_t *base,const uint32_t *patch,unsigned n){
 for(unsigned i=0;i<n;i++){
  uint32_t b=base[i],p=patch[i];
  unsigned a=p>>24,ba=b>>24;
  if(!a){out[i]=b;continue;}
  if(a==255||!ba){out[i]=p;continue;}
  unsigned back=(ba*(255-a)+127)/255,oa=a+back;
  uint32_t v=oa<<24;
  for(unsigned shift=0;shift<24;shift+=8){
   unsigned value=(((p>>shift)&255)*a+((b>>shift)&255)*back+oa/2)/oa;
   v|=(uint32_t)value<<shift;
  }
  out[i]=v;
 }
}
unsigned frog_pose(float age,unsigned blink,unsigned available){
 unsigned pose=FROG_IDLE;
 if(age<0.075f)pose=FROG_TONGUE;
 else if(age<0.14f)pose=FROG_LIP;
 else if(blink<45000u|| (blink>=95000u&&blink<140000u))pose=FROG_HALF;
 else if(blink<95000u)pose=FROG_BLINK;
 return pose<available?pose:FROG_IDLE;
}
int frog_mouth_loaded(float age){return age>=0.10f;}
ChainPoint frog_muzzle(ChainPoint center,float dx,float dy){
 return (ChainPoint){center.x+dx*FROG_MUZZLE,center.y+dy*FROG_MUZZLE};
}
float frog_guide_hit(ChainPoint start,ChainPoint direction,ChainPoint target,float limit){
 if(limit<=0)return 0;
 float hit=chain_hit_time(start.x-target.x,start.y-target.y,
  direction.x*limit,direction.y*limit,20);
 return hit>=0?hit*limit:limit;
}
