#ifndef ZUMA_TRACK_H
#define ZUMA_TRACK_H
#include <stdint.h>
typedef struct {unsigned split,count; unsigned start[16],end[16];} TrackLayout;
int track_layout(const uint8_t *data,unsigned size,unsigned points,TrackLayout *out);
int track_hidden(const TrackLayout *layout,unsigned raw);
#endif
