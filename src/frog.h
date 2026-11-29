#ifndef ZUMA_FROG_H
#define ZUMA_FROG_H
#include "chain.h"
#include <stdint.h>
enum { FROG_IDLE, FROG_HALF, FROG_BLINK, FROG_LIP, FROG_TONGUE, FROG_POSES };
#define FROG_MUZZLE 19.0f
#define FROG_GUIDE_RANGE 480.0f
/* Compose sparse original animation overlays; output may alias patch. */
void frog_compose(uint32_t *out,const uint32_t *base,const uint32_t *patch,unsigned n);
unsigned frog_pose(float fire_age,unsigned blink_phase_us,unsigned available);
int frog_mouth_loaded(float fire_age);
ChainPoint frog_muzzle(ChainPoint center,float dx,float dy);
float frog_guide_hit(ChainPoint start,ChainPoint direction,ChainPoint target,float limit);
#endif
