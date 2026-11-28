#ifndef ZUMA_PAD_H
#define ZUMA_PAD_H
#include <stdint.h>
/* Public Q2 Devices text protocol, not a Bluetooth driver. */
typedef struct {int kind,a,b,c;} PadEvent;
typedef struct {
 unsigned buttons;
 int lx,ly,rx,ry,lt,rt;
 int game,dir;
 uint64_t repeat_at;
 PadEvent pending[8];
 unsigned count,index;
} Pad;
void pad_mode(Pad *p,int game);
int pad_report(Pad *p,const char *line,uint64_t now);
int pad_next(Pad *p,uint64_t now,PadEvent *out);
#endif
