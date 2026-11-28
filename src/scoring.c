#include "scoring.h"
/* Existing beta coefficients are provisional, not a verified iPod formula. */
unsigned zuma_match_points(unsigned balls,unsigned combo,int gap){
 return balls*10u+(combo>1?(combo-1)*100u:0u)+(gap?50u:0u);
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

/* The original manual specifies the effects, not their numeric constants.
 * These provisional values are isolated for comparison against iPod footage. */
float zuma_shot_speed(int accuracy){return accuracy?390.0f:260.0f;}
int zuma_gap_before_hit(float gap_time,float hit_time){
 return gap_time>=0.0f&&gap_time<=1.0f&&gap_time<hit_time;
}
unsigned zuma_streak_bonus(unsigned streak){
 return streak>=5?(streak>10?10:streak)*10u:0;
}

/* Provisional unit: a destroyed marble contributes its base value only. */
unsigned zuma_destroyed_points(unsigned balls){return balls*10u;}

unsigned zuma_next_stage(unsigned index,unsigned count){return index<count?index+1:count;}

/* Zuma Deluxe reference rules, not verified for the iPod executable. */
unsigned zuma_coin_points(unsigned temple){
 return temple>=1&&temple<=12?500u+100u*((temple-1)%3):0u;
}
unsigned zuma_award_lives(unsigned score,unsigned *paid,unsigned lives){
 unsigned crossed=score/50000u;
 if(crossed<=*paid)return lives;
 unsigned earned=crossed-*paid;
 *paid=crossed;
 if(lives>=99)return 99;
 return earned>99-lives?99:lives+earned;
}
