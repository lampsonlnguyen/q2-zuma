#include "dialog.h"
#include <string.h>

static const char glyph_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:;!?'-/()_\"=+%";
static const unsigned char glyphs[][7] = {
    { 14, 17, 17, 31, 17, 17, 17 }, { 30, 17, 17, 30, 17, 17, 30 }, { 14, 17, 16, 16, 16, 17, 14 },
    { 30, 17, 17, 17, 17, 17, 30 }, { 31, 16, 16, 30, 16, 16, 31 }, { 31, 16, 16, 30, 16, 16, 16 },
    { 14, 17, 16, 23, 17, 17, 15 }, { 17, 17, 17, 31, 17, 17, 17 }, { 14, 4, 4, 4, 4, 4, 14 },
    { 7, 2, 2, 2, 2, 18, 12 },      { 17, 18, 20, 24, 20, 18, 17 }, { 16, 16, 16, 16, 16, 16, 31 },
    { 17, 27, 21, 21, 17, 17, 17 }, { 17, 17, 25, 21, 19, 17, 17 }, { 14, 17, 17, 17, 17, 17, 14 },
    { 30, 17, 17, 30, 16, 16, 16 }, { 14, 17, 17, 17, 21, 18, 13 }, { 30, 17, 17, 30, 20, 18, 17 },
    { 15, 16, 16, 14, 1, 1, 30 },   { 31, 4, 4, 4, 4, 4, 4 },       { 17, 17, 17, 17, 17, 17, 14 },
    { 17, 17, 17, 17, 17, 10, 4 },  { 17, 17, 17, 21, 21, 21, 10 }, { 17, 17, 10, 4, 10, 17, 17 },
    { 17, 17, 10, 4, 4, 4, 4 },     { 31, 1, 2, 4, 8, 16, 31 },     { 14, 17, 19, 21, 25, 17, 14 },
    { 4, 12, 4, 4, 4, 4, 14 },      { 14, 17, 1, 2, 4, 8, 31 },     { 31, 2, 4, 2, 1, 17, 14 },
    { 2, 6, 10, 18, 31, 2, 2 },     { 31, 16, 30, 1, 1, 17, 14 },   { 6, 8, 16, 30, 17, 17, 14 },
    { 31, 1, 2, 4, 8, 8, 8 },       { 14, 17, 17, 14, 17, 17, 14 }, { 14, 17, 17, 15, 1, 2, 12 },
    { 0, 0, 0, 0, 0, 12, 12 },      { 0, 0, 0, 0, 12, 4, 8 },       { 0, 12, 12, 0, 12, 12, 0 },
    { 0, 12, 12, 0, 12, 4, 8 },     { 4, 4, 4, 4, 4, 0, 4 },        { 14, 17, 1, 2, 4, 0, 4 },
    { 4, 4, 8, 0, 0, 0, 0 },        { 0, 0, 0, 31, 0, 0, 0 },       { 1, 1, 2, 4, 8, 16, 16 },
    { 2, 4, 8, 8, 8, 4, 2 },        { 8, 4, 2, 2, 2, 4, 8 },        { 0, 0, 0, 0, 0, 0, 31 },
    { 10, 10, 0, 0, 0, 0, 0 },      { 0, 0, 31, 0, 31, 0, 0 },      { 0, 4, 4, 31, 4, 4, 0 },
    { 24, 25, 2, 4, 8, 19, 3 },
};
/* Ampersand is used in Exit & Save. Keep the platform's original font
 * intact for startup errors; this renderer is only used inside dialogs. */
static const unsigned char ampersand[]={12,18,20,8,21,18,13};
static const unsigned char *glyph_for(char c){
 if(c>='a'&&c<='z')c=(char)(c-'a'+'A');
 if(c=='&')return ampersand;
 if(!c)return 0;
 const char *p=strchr(glyph_chars,c);
 return p?glyphs[p-glyph_chars]:0;
}
static int bounds(const unsigned char *g,int *left){
 if(!g){*left=0;return 3;}
 unsigned mask=0;for(int y=0;y<7;y++)mask|=g[y];
 int l=0,r=4;
 while(l<5&&!(mask&(16u>>l)))l++;
 while(r>l&&!(mask&(16u>>r)))r--;
 *left=l;return l<5?r-l+1:3;
}
int dialog_text_width(const char *s,int scale){
 if(!s||scale<1||scale>2)return 0;
 int width=0;
 for(;*s;s++){int l;width+=(bounds(glyph_for(*s),&l)+1)*scale;}
 return width?width-scale:0;
}
int dialog_text_scale(const char *s,int width,int preferred){
 int scale=preferred>=2?2:1;
 while(scale>1&&dialog_text_width(s,scale)>width)scale--;
 return scale;
}
static void dot(uint32_t *dst,int w,int h,int x,int y,int scale,uint32_t c,int l,int r){
 for(int yy=0;yy<scale;yy++)for(int xx=0;xx<scale;xx++){
  int dx=x+xx,dy=y+yy;
  if(dx>=l&&dx<r&&dx>=0&&dx<w&&dy>=0&&dy<h)dst[dy*w+dx]=c;
 }
}
void dialog_text(uint32_t *dst,int w,int h,const char *s,int cx,int y,int max_width,int preferred,uint32_t rgb){
 if(!dst||!s||w<=0||h<=0||max_width<=0)return;
 int scale=dialog_text_scale(s,max_width,preferred);
 int left=cx-max_width/2,right=left+max_width;
 int x=cx-dialog_text_width(s,scale)/2;
 for(;*s;s++){
  const unsigned char *g=glyph_for(*s);int l,gw=bounds(g,&l);
  if(g)for(int row=0;row<7;row++)for(int col=0;col<gw;col++)
   if(g[row]&(16u>>(col+l))){
    dot(dst,w,h,x+col*scale+1,y+row*scale+1,scale,0x181c12,left,right);
   }
  if(g)for(int row=0;row<7;row++)for(int col=0;col<gw;col++)
   if(g[row]&(16u>>(col+l)))dot(dst,w,h,x+col*scale,y+row*scale,scale,rgb,left,right);
  x+=(gw+1)*scale;
 }
}
DialogRect dialog_row(int count,int row){
 if(count<1||count>6||row<0||row>=count)return (DialogRect){0,0,0,0};
 /* 6 rows fit within the original-style stone panel. */
 return (DialogRect){63,108+(6-count)*12+row*24,249,22};
}
int dialog_contains(DialogRect r,int x,int y){
 return r.w>0&&r.h>0&&x>=r.x&&x<r.x+r.w&&y>=r.y&&y<r.y+r.h;
}
int dialog_pick_row(int count,int x,int y){
 for(int i=0;i<count&&i<6;i++)if(dialog_contains(dialog_row(count,i),x,y))return i;
 return -1;
}
int dialog_volume_index(unsigned volume){return (int)((volume>100?100:volume)+12)/25;}
