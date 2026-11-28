#include "scoring.h"
#include <assert.h>
int main(void){
 assert(zuma_match_points(3,1,0)==30);
 assert(zuma_match_points(4,2,1)==130);
 assert(!zuma_goal_met(499,500));
 assert(zuma_goal_met(500,500));
 assert(zuma_goal_met(600,500));
 assert(!zuma_goal_met(500,0));
 assert(zuma_meter_width(0,500,125)==0);
 assert(zuma_meter_width(250,500,125)==62);
 assert(zuma_meter_width(500,500,125)==125);
 assert(zuma_meter_width(600,500,125)==125);
 assert(zuma_meter_width(10,0,125)==0);
 assert(zuma_clear_bonus(0)==0);
 assert(zuma_clear_bonus(100)==50);
 assert(zuma_clear_bonus(9000)==4090);
 assert(zuma_shot_speed(0)==260.0f);
 assert(zuma_shot_speed(1)>zuma_shot_speed(0));
 assert(zuma_gap_before_hit(0.25f,0.5f));
 assert(!zuma_gap_before_hit(0.75f,0.5f));
 assert(!zuma_gap_before_hit(-1.0f,2.0f));
 assert(!zuma_gap_before_hit(0.5f,0.5f));
 assert(zuma_streak_bonus(4)==0);
 assert(zuma_streak_bonus(5)==50);
 assert(zuma_streak_bonus(100)==100);
 assert(zuma_destroyed_points(3)==30);
 assert(zuma_destroyed_points(5)==50);
 assert(zuma_next_stage(0,76)==1);
 assert(zuma_next_stage(74,76)==75);
 assert(zuma_next_stage(75,76)==76);
 assert(zuma_next_stage(76,76)==76);
 assert(zuma_next_stage(0,0)==0);
 return 0;
}
