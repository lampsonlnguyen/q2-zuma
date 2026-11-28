#ifndef ZUMA_MUSIC_H
#define ZUMA_MUSIC_H
#include "ps.h"
#define MUSIC_CAP (5u*1024u*1024u)
Sound music_load(Zip *z,const char *name);
#endif
