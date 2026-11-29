#ifndef ZUMA_CHAIN_H
#define ZUMA_CHAIN_H
void chain_close_gaps(float *dist,const unsigned char *balls,int count,float dt);
/* Earliest contact along a segment, or -1 when there is no contact. */
float chain_hit_time(float dx,float dy,float vx,float vy,float radius);
/* Contiguous equal-color run containing index. Returns its length. */
int chain_run(const float *dist,const unsigned char *balls,int count,int index,int *lo,int *hi);
/* Earliest run of at least three; zero if none. */
int chain_first_match(const float *dist,const unsigned char *balls,int count,int *lo,int *hi);
/* Automatic cascades require both logical and animated contact. */
int chain_reconnect_match(const float *dist,const float *offset,const unsigned char *balls,int count,int *lo,int *hi);
/* Whether either logical or displayed positions still have an open gap. */
int chain_has_gap(const float *dist,const float *offset,int count);
/* Mask of colors remaining in a chain; ignore invalid values. */
unsigned chain_color_mask(const unsigned char *balls,int count,unsigned colors);
/* Map a random draw uniformly onto the allowed colors. */
unsigned chain_choose_color(unsigned mask,unsigned colors,unsigned draw);
/* Mark all visible ball centers within a circular blast. Returns the count
 * of newly marked balls; previously marked entries are retained. */
typedef struct {float x,y;} ChainPoint;
#define CHAIN_BOUND_BLOCK 16
#define CHAIN_BOUND_COUNT(n) (((n)+CHAIN_BOUND_BLOCK-1)/CHAIN_BOUND_BLOCK)
typedef struct {float minx,miny,maxx,maxy;} ChainBounds;
/* Each block bounds its original samples. Include the next sample's block
 * when testing fractional intervals. Caller supplies CHAIN_BOUND_COUNT(n). */
void chain_build_bounds(const ChainPoint *path,int n,ChainBounds *bounds);
float chain_track_hit_fast(const ChainPoint *path,const unsigned char *hidden,int n,
 const ChainBounds *bounds,float from,float to,ChainPoint a,ChainPoint b,float radius);
/* Fractional track coordinate; clamp outside the sampled path. */
ChainPoint chain_track_point(const ChainPoint *path,int count,float distance);
/* True only for visible on-track centers (not tunnels or off-track). */
int chain_track_visible(const unsigned char *hidden,int count,float distance);
/* Earliest collision with a ball moving along sampled track segments.
 * Both projectile and track movement span the same normalized frame. */
float chain_track_hit(const ChainPoint *path,const unsigned char *hidden,int count,
 float from,float to,ChainPoint shot_from,ChainPoint shot_to,float radius);
unsigned chain_mark_blast(const ChainPoint *points,const unsigned char *visible,
 unsigned char *marked,int count,ChainPoint center,float radius);
#endif
