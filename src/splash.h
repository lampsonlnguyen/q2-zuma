#ifndef ZUMA_SPLASH_H
#define ZUMA_SPLASH_H
#include <stdint.h>
/* Render the IPG's exact 320x216 LCD5 launch image into the original 4:3 canvas. */
int splash_draw(const uint8_t *data,unsigned size,uint32_t *out,unsigned width,unsigned height);
#endif
