#ifndef ZUMA_DIALOG_H
#define ZUMA_DIALOG_H
#include <stdint.h>
typedef struct {int x,y,w,h;} DialogRect;
/* Small proportional fallback using the port's existing bitmap glyphs.
 * Neither the font nor the layout is the recovered iPod implementation. */
int dialog_text_width(const char *s,int scale);
int dialog_text_scale(const char *s,int width,int preferred);
void dialog_text(uint32_t *dst,int width,int height,const char *s,int cx,int y,int max_width,int preferred,uint32_t rgb);
DialogRect dialog_row(int count,int row);
int dialog_contains(DialogRect r,int x,int y);
int dialog_pick_row(int count,int x,int y);
int dialog_volume_index(unsigned volume);
#endif
