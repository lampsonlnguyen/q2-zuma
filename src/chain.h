#ifndef ZUMA_CHAIN_H
#define ZUMA_CHAIN_H
void chain_close_gaps(float *dist,const unsigned char *balls,int count,float dt);
/* Earliest contact along a segment, or -1 when there is no contact. */
float chain_hit_time(float dx,float dy,float vx,float vy,float radius);
/* Contiguous equal-color run containing index. Returns its length. */
int chain_run(const float *dist,const unsigned char *balls,int count,int index,int *lo,int *hi);
/* Earliest run of at least three; zero if none. */
int chain_first_match(const float *dist,const unsigned char *balls,int count,int *lo,int *hi);
/* Mask of colors remaining in a chain; ignore invalid values. */
unsigned chain_color_mask(const unsigned char *balls,int count,unsigned colors);
/* Map a random draw uniformly onto the allowed colors. */
unsigned chain_choose_color(unsigned mask,unsigned colors,unsigned draw);
#endif
