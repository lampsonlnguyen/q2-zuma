#ifndef ZUMA_CHAIN_H
#define ZUMA_CHAIN_H
void chain_close_gaps(float *dist,const unsigned char *balls,int count,float dt);
/* Earliest contact along a segment, or -1 when there is no contact. */
float chain_hit_time(float dx,float dy,float vx,float vy,float radius);
#endif
