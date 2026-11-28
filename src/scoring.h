#ifndef ZUMA_SCORING_H
#define ZUMA_SCORING_H
unsigned zuma_match_points(unsigned balls,unsigned combo,int gap);
int zuma_goal_met(unsigned earned,unsigned goal);
unsigned zuma_meter_width(unsigned earned,unsigned goal,unsigned width);
unsigned zuma_clear_bonus(unsigned distance);
#endif
