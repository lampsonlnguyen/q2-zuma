#include "scoring.h"
/* Existing beta coefficients are provisional, not a verified iPod formula. */
unsigned zuma_match_points(unsigned balls,unsigned combo,int gap){
 return balls*10u*(combo?combo:1)+(gap?50u:0u);
}
int zuma_goal_met(unsigned earned,unsigned goal){return goal>0&&earned>=goal;}
unsigned zuma_meter_width(unsigned earned,unsigned goal,unsigned width){
 if(!goal)return 0;
 if(earned>=goal)return width;
 /* Bounded stage goals and display widths; no 64-bit divide on target. */
 return earned*width/goal;
}

/* Provisional distance-based completion reward, capped for malformed input. */
unsigned zuma_clear_bonus(unsigned distance){return (distance>8192?8192:distance)/20*10;}
