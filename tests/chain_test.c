#include "chain.h"
#include <assert.h>
#include <math.h>
static void near(float a,float b){assert(fabsf(a-b)<0.001f);}
int main(void){
 unsigned char b[]={1,1,1,2};float d[]={100,80,20,0};
 chain_close_gaps(d,b,4,0.1f);
 near(d[0],85);near(d[1],65);near(d[2],20);near(d[3],0);
 chain_close_gaps(d,b,4,1);near(d[0],60);near(d[1],40);
 unsigned char other[]={1,1,2,2};float e[]={100,80,20,0};
 chain_close_gaps(e,other,4,0.1f);near(e[0],100);near(e[2],25.5f);near(e[3],5.5f);
 near(chain_hit_time(-50,0,100,0,20),0.3f);
 near(chain_hit_time(-50,20,100,0,20),0.5f);
 near(chain_hit_time(0,0,0,0,20),0);
 assert(chain_hit_time(-50,21,100,0,20)<0);
 assert(chain_hit_time(-50,0,-100,0,20)<0);
 assert(chain_hit_time(-50,0,10,0,20)<0);
 /* Moving target collision, curved path interpolation and tunnel clipping. */
 ChainPoint route[]={{0,0},{10,0},{10,10},{20,10},{30,10}};
 unsigned char tunnel[]={0,1,0,0,0};
 ChainPoint interp=chain_track_point(route,5,1.5f);
 near(interp.x,10);near(interp.y,5);
 near(chain_track_point(route,5,-1).x,0);
 near(chain_track_point(route,5,5).x,30);
 assert(!chain_track_visible(tunnel,5,-0.1f));
 assert(!chain_track_visible(tunnel,5,1.2f));
 assert(!chain_track_visible(tunnel,5,5));
 near(chain_track_hit(route,0,5,0,1,(ChainPoint){20,0},(ChainPoint){0,0},2),0.6f);
 /* The chord between endpoints would miss the corner at (10,0). */
 near(chain_track_hit(route,0,5,0,2,(ChainPoint){10,0},(ChainPoint){10,0},1),0.45f);
 assert(chain_track_hit(route,tunnel,5,1,2,(ChainPoint){10,5},(ChainPoint){10,5},1)<0);
 near(chain_track_hit(route,tunnel,5,1,3,(ChainPoint){10,10},(ChainPoint){10,10},1),0.5f);
 near(chain_track_hit(route,tunnel,5,3,1,(ChainPoint){15,10},(ChainPoint){15,10},1),0.2f);
 assert(chain_track_hit(route,tunnel,5,1.5f,1.5f,(ChainPoint){10,5},(ChainPoint){10,5},1)<0);
 near(chain_track_hit(route,tunnel,5,-1,0.5f,(ChainPoint){0,0},(ChainPoint){0,0},1),2.0f/3);
 assert(chain_track_hit(route,tunnel,5,0,1,(ChainPoint){11,0},(ChainPoint){11,0},1)<0);
 int lo,hi;
 unsigned char colors[]={2,2,2,1,1,1,1};
 float distances[]={180,160,140,100,80,60,20};
 assert(chain_run(distances,colors,7,4,&lo,&hi)==3&&lo==3&&hi==5);
 assert(chain_run(distances,colors,7,6,&lo,&hi)==1&&lo==6&&hi==6);
 assert(chain_first_match(distances,colors,7,&lo,&hi)==3&&lo==0&&hi==2);
 assert(!chain_run(distances,colors,7,7,&lo,&hi));
 assert(!chain_first_match(distances,colors,2,&lo,&hi));
 /* Reconnection must wait for the rendered positions, not merely the
  * target distances. Direct shot matching retains its logical semantics. */
 float settled[]={100,80,60,40,20};
 float anim[]={0,0,-12,-12,-12};
 unsigned char match[]={2,2,2,3,3};
 assert(chain_run(settled,match,5,1,&lo,&hi)==3);
 assert(chain_has_gap(settled,anim,5));
 assert(!chain_reconnect_match(settled,anim,match,5,&lo,&hi));
 assert(lo==0&&hi==-1);
 anim[2]=anim[3]=anim[4]=-1;
 assert(!chain_has_gap(settled,anim,5));
 assert(chain_reconnect_match(settled,anim,match,5,&lo,&hi)==3&&lo==0&&hi==2);
 /* Visual contact alone cannot bridge a logical gap. */
 float open[]={100,80,45};float drawn[]={0,0,15};
 assert(chain_has_gap(open,drawn,3));
 assert(!chain_reconnect_match(open,drawn,match,3,&lo,&hi));
 assert(!chain_has_gap(open,drawn,0));
 assert(!chain_reconnect_match(open,drawn,match,0,&lo,&hi));
 /* Multiple gaps close without reversing order or overlapping balls. */
 float multi[]={200,180,120,100,40,20};
 unsigned char mc[]={1,1,1,2,3,3};
 for(int frame=0;frame<120;frame++){
  chain_close_gaps(multi,mc,6,0.025f);
  for(int i=1;i<6;i++)assert(multi[i-1]-multi[i]>=19.999f);
 }
 assert(!chain_has_gap(multi,0,6));
 unsigned char remaining[]={1,4,4,6,255};
 assert(chain_color_mask(remaining,5,6)==((1u<<1)|(1u<<4)));
 assert(chain_color_mask(remaining,0,6)==0);
 assert(chain_choose_color(18,6,0)==1);
 assert(chain_choose_color(18,6,1)==4);
 assert(chain_choose_color(18,6,2)==1);
 assert(chain_choose_color(16,6,99)==4);
 assert(chain_choose_color(0,6,7)==1);
 assert(chain_choose_color(64,6,7)==1);
 assert(chain_choose_color(0,0,7)==0);
 ChainPoint points[]={{0,0},{30,40},{51,0},{10,0},{-40,0}};
 unsigned char visible[]={1,1,1,0,1},marked[]={1,0,0,0,0};
 assert(chain_mark_blast(points,visible,marked,5,(ChainPoint){0,0},50)==2);
 assert(marked[0]&&marked[1]&&!marked[2]&&!marked[3]&&marked[4]);
 assert(chain_mark_blast(points,visible,marked,5,(ChainPoint){0,0},50)==0);
 assert(chain_mark_blast(points,visible,marked,5,(ChainPoint){0,0},0)==0);
 ChainPoint other_track[]={{5,5},{100,100}};
 unsigned char ov[]={1,1},om[]={0,0};
 assert(chain_mark_blast(other_track,ov,om,2,(ChainPoint){0,0},50)==1);
 assert(om[0]&&!om[1]);
 /* Compare the optimized broad phase against the exact original sweep,
  * including reverse travel, hidden intervals, partial blocks and corners. */
 ChainPoint curve[49];unsigned char hide[49];
 ChainBounds bounds[CHAIN_BOUND_COUNT(49)];
 for(int i=0;i<49;i++){curve[i]=(ChainPoint){(float)(i%17)*3,(float)(i/17)*13+(i%5)};hide[i]=(unsigned char)(i%7==3);}
 chain_build_bounds(curve,49,bounds);
 unsigned rng=17;
 for(int i=0;i<12000;i++){
  float v[6];for(int j=0;j<6;j++){rng=rng*1664525u+1013904223u;v[j]=(float)((rng>>16)%240-0u)*0.25f-10;}
  ChainPoint a={v[2],v[3]},b={v[4],v[5]};
  float exact=chain_track_hit(curve,hide,49,v[0],v[1],a,b,4);
  assert(chain_track_hit_fast(curve,hide,49,bounds,v[0],v[1],a,b,4)==exact);
 }
 /* A segment crossing block 0/1 must not be rejected between their AABBs. */
 ChainPoint bridge[17];for(int i=0;i<16;i++)bridge[i]=(ChainPoint){0,0};
 bridge[16]=(ChainPoint){100,0};ChainBounds bb[CHAIN_BOUND_COUNT(17)];
 chain_build_bounds(bridge,17,bb);
 ChainPoint mid={50,0};
 assert(chain_track_hit_fast(bridge,0,17,bb,15,16,mid,mid,1)==chain_track_hit(bridge,0,17,15,16,mid,mid,1));
 return 0;
}
