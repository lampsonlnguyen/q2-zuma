#ifndef ZUMA_RENDER_FAST_H
#define ZUMA_RENDER_FAST_H
#include <stdint.h>
/* Rotate an XRGB landscape view into the portrait framebuffer. Stride is
 * measured in uint32_t pixels; output is identical to the original loop. */
void render_rotate(uint32_t *dst,unsigned stride,const uint32_t *src,int w,int h);
/* Identical integer nearest-neighbor sampling to the original hud_blit. */
void render_scale(uint32_t *dst,int dw,int dh,const uint32_t *src,int w,int h);
/* Place an already scaled image on a black canvas. Rect must fit. */
void render_place(uint32_t *dst,int dw,int dh,const uint32_t *src,int w,int h,int x,int y);
/* Saturating additive RGB, preserving destination alpha; src is premultiplied. */
uint32_t render_add_rgb(uint32_t dst,uint32_t src);
unsigned render_elapsed(uint64_t start,uint64_t end);
#endif
