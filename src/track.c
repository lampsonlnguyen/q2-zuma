#include "track.h"
static unsigned u16(const uint8_t *p){return p[0]|((unsigned)p[1]<<8);}
static unsigned u32(const uint8_t *p){return u16(p)|(u16(p+2)<<16);}
int track_layout(const uint8_t *d,unsigned size,unsigned points,TrackLayout *out){
 if(!d||!out||size<12||points<2)return 0;
 unsigned split=u32(d),n0=u16(d+6),n1=u16(d+10);
 if(split<2||split>points||(split<points&&points-split<2)||n0>16||n1>16-n0||size<12+8*(n0+n1)||(split==points&&n1))return 0;
 TrackLayout t={0};t.split=split;t.count=n0+n1;
 for(unsigned i=0;i<t.count;i++){
  unsigned s=u32(d+12+8*i),e=u32(d+16+8*i);
  if(s>=e||e>points||(i<n0?e>split:s<split))return 0;
  t.start[i]=s;t.end[i]=e;
 }
 *out=t;return 1;
}
int track_hidden(const TrackLayout *t,unsigned raw){
 for(unsigned i=0;i<t->count;i++)if(raw>=t->start[i]&&raw<t->end[i])return 1;
 return 0;
}
