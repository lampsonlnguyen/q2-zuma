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
/* Returns the following stage index, or count at adventure completion.
 * A completion sentinel is never used as an index into the stage table. */
unsigned zuma_next_stage(unsigned index,unsigned count);
unsigned zuma_coin_points(unsigned temple);
unsigned zuma_award_lives(unsigned score,unsigned *paid,unsigned lives);
#endif
