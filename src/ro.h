#ifndef ZUMA_RO_H
#define ZUMA_RO_H
#include <stdint.h>
typedef struct { const uint8_t *data; unsigned size; } Resource;
int ro_get(const uint8_t *data,unsigned size,const char kind[4],unsigned id,Resource *out);
int ro_plane(Resource r,unsigned *w,unsigned *h,uint32_t pal[256],const uint8_t **pixels);
int ro_sprite(Resource bank,unsigned id,uint32_t *out,unsigned cap,unsigned *w,unsigned *h);
/* Compatibility alias: all aBST colors use little-endian RGBA4444. */
int ro_sprite_menu(Resource bank,unsigned id,uint32_t *out,unsigned cap,unsigned *w,unsigned *h);
#endif
