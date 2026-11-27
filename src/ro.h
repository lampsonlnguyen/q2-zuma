#ifndef ZUMA_RO_H
#define ZUMA_RO_H
#include <stdint.h>
typedef struct { const uint8_t *data; unsigned size; } Resource;
int ro_get(const uint8_t *data,unsigned size,const char kind[4],unsigned id,Resource *out);
int ro_plane(Resource r,unsigned *w,unsigned *h,uint32_t pal[256],const uint8_t **pixels);
#endif
