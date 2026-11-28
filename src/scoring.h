#ifndef ZUMA_SCORING_H
#define ZUMA_SCORING_H
unsigned zuma_match_points(unsigned balls,unsigned combo,int gap);
int zuma_goal_met(unsigned earned,unsigned goal);
unsigned zuma_meter_width(unsigned earned,unsigned goal,unsigned width);
unsigned zuma_clear_bonus(unsigned distance);
float zuma_shot_speed(int accuracy);
int zuma_gap_before_hit(float gap_time,float hit_time);
unsigned zuma_streak_bonus(unsigned streak);
unsigned zuma_destroyed_points(unsigned balls);
#endif
