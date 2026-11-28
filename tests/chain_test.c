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
 int lo,hi;
 unsigned char colors[]={2,2,2,1,1,1,1};
 float distances[]={180,160,140,100,80,60,20};
 assert(chain_run(distances,colors,7,4,&lo,&hi)==3&&lo==3&&hi==5);
 assert(chain_run(distances,colors,7,6,&lo,&hi)==1&&lo==6&&hi==6);
 assert(chain_first_match(distances,colors,7,&lo,&hi)==3&&lo==0&&hi==2);
 assert(!chain_run(distances,colors,7,7,&lo,&hi));
 assert(!chain_first_match(distances,colors,2,&lo,&hi));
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
 return 0;
}
