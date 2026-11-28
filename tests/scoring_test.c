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
 return 0;
}
