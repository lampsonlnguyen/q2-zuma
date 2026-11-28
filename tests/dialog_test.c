#include "dialog.h"
#include <assert.h>
static uint32_t fb[375*320];
int main(void){
 assert(dialog_text_width("III",1)<dialog_text_width("WWW",1));
 assert(dialog_text_width("&",1)==5);
 assert(dialog_text_scale("SET EFFECTS VOLUME",240,2)==2);
 assert(dialog_text_scale("A VERY LONG LABEL THAT DOES NOT FIT",100,2)==1);
 for(int n=1;n<=6;n++)for(int i=0;i<n;i++){
  DialogRect r=dialog_row(n,i);
  assert(r.y>=108&&r.y+r.h<=252);
  assert(dialog_pick_row(n,r.x,r.y)==i);
  assert(dialog_pick_row(n,r.x+r.w-1,r.y+r.h-1)==i);
  assert(dialog_pick_row(n,r.x+r.w,r.y)==-1);
  assert(dialog_pick_row(n,r.x,r.y+r.h)==-1);
 }
 assert(dialog_pick_row(0,100,100)==-1);
 assert(dialog_volume_index(80)==3&&dialog_volume_index(0)==0&&dialog_volume_index(100)==4);
 dialog_text(fb,375,320,"EXIT & SAVE",187,110,200,2,0xffdd58);
 int found=0;
 for(int y=0;y<320;y++)for(int x=0;x<375;x++)if(fb[y*375+x]){
  assert(x>=87&&x<287&&y>=110&&y<125);found++;
 }
 assert(found>0);
 dialog_text(fb,375,320,"CLIPPED",0,-3,30,2,0xffffff);
 return 0;
}
