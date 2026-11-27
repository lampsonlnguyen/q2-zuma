/* SPDX-License-Identifier: GPL-3.0-only
 * Zuma native gameplay adaptation for Shanling Q2.
 * Fixed-size data, deterministic integer geometry, no heap or libm.
 */
#include "app.h"
enum { READY=0,RUNNING=1,PAUSED=2,LOST=3,WON=4,SPACING=20,RADIUS=10,START_COUNT=14,FINAL_HEAD=1550 };
#include "zuma_assets.h"
static int current_level;
static Point frog;
static int absi(int n){return n<0?-n:n;}
static int length(int x,int y){ /* integer sqrt, bounded 32-bit coordinates */
 unsigned n=(unsigned)(x*x+y*y),r=0,bit=1u<<30;
 while(bit>n)bit>>=2;
 while(bit){if(n>=r+bit){n-=r+bit;r=(r>>1)+bit;}else r>>=1;bit>>=2;}
 return (int)r;
}
/* Cache all path coordinates once. No sqrt/divisions per marble per frame. */
enum { PATH_CAP=4096 };
static Point path_cache[PATH_CAP];
static int path_count;
static void init_path(void){
 if(path_count)return;
 const struct level_asset *l=&levels[current_level];
 frog=l->frog;
 for(int s=0;s<l->count-1;s++){
  Point p=l->track[s],q=l->track[s+1];
  int dx=q.x-p.x,dy=q.y-p.y,steps=length(dx,dy);
  for(int k=0;k<steps&&path_count<PATH_CAP;k++){
   Point pt={p.x+dx*k/steps,p.y+dy*k/steps};
   path_cache[path_count++]=pt;
  }
 }
 if(path_count<PATH_CAP)path_cache[path_count++]=l->track[l->count-1];
}
static int total_path(void){init_path();return path_count-1;}
static Point position(int distance){
 init_path();
 if(distance<0)distance=0;
 if(distance>=path_count)distance=path_count-1;
 return path_cache[distance];
}
static unsigned rnd(struct app *a){unsigned x=a->rng;x^=x<<13;x^=x>>17;x^=x<<5;a->rng=x;return x;}
static int color(struct app *a){return (int)(rnd(a)%5u);}
static void begin(struct app *a){
 a->rng^=a->ticks+0x9e3779b9u;if(!a->rng)a->rng=0x12345678u;
 a->phase=RUNNING;a->count=START_COUNT;a->head=START_COUNT*SPACING;
 a->remaining=30+10*a->level;
 current_level=a->level-1;path_count=0;
 a->step_acc=a->flash=a->shot_age=0;a->shot_active=a->shots_fired=0;
 a->angle=0;a->wheel=0;
 for(int i=0;i<a->count;i++)a->balls[i]=(unsigned char)color(a);
 a->loaded=color(a);a->next_color=color(a);
 init_path();
}
int app_init(struct app *a,unsigned long best){
 *a=(struct app){0};a->rng=0x712ab47cu;a->best=best<10000000u?(unsigned)best:0;a->phase=READY;a->level=1;a->lives=3;current_level=0;path_count=0;init_path();return 1;
}
static const Point aim[32]={
 {0,-256},{50,-251},{98,-237},{142,-213},{181,-181},{213,-142},{237,-98},{251,-50},
 {256,0},{251,50},{237,98},{213,142},{181,181},{142,213},{98,237},{50,251},
 {0,256},{-50,251},{-98,237},{-142,213},{-181,181},{-213,142},{-237,98},{-251,50},
 {-256,0},{-251,-50},{-237,-98},{-213,-142},{-181,-181},{-142,-213},{-98,-237},{-50,-251}
};
static void shoot(struct app *a){
 if(a->phase!=RUNNING||a->shot_active)return;
 a->shot_active=1;a->shot_x=frog.x*256;a->shot_y=frog.y*256;
 a->shot_dx=aim[a->angle].x;a->shot_dy=aim[a->angle].y;
 a->shot_color=a->loaded;a->loaded=a->next_color;a->next_color=color(a);
 a->shot_age=0;a->shots_fired++;
}
static void win_if_empty(struct app *a){
 if(a->count==0&&a->remaining==0){a->phase=WON;a->flash=700;if(a->score>a->best){a->best=a->score;a->save_pending=1;}}
}
static void insert_at(struct app *a,int at,int c){
 if(a->count>=MAX_BALLS){a->phase=LOST;return;}
 if(at<0)at=0;
 if(at>a->count)at=a->count;
 for(int i=a->count;i>at;i--)a->balls[i]=a->balls[i-1];
 a->balls[at]=(unsigned char)c;a->count++;
 int lo=at,hi=at;
 while(lo>0&&a->balls[lo-1]==c)lo--;
 while(hi+1<a->count&&a->balls[hi+1]==c)hi++;
 if(hi-lo+1>=3){
  int removed=hi-lo+1;
  for(int i=hi+1;i<a->count;i++)a->balls[i-removed]=a->balls[i];
  a->count-=removed;a->head-=removed*SPACING;
  if(a->head<SPACING)a->head=SPACING;
  a->score+=(unsigned)(removed*10+(removed>3?(removed-3)*15:0));
  a->flash=260;a->sound_pending=1;a->sound_event=1;
  if(a->score>a->best){a->best=a->score;a->save_pending=1;}
  /* Collapse adjacent matching runs after a removal. */
  int join=lo;
  while(join>0&&join<a->count&&a->balls[join-1]==a->balls[join]){
   int c2=a->balls[join],l=join-1,h=join;
   while(l>0&&a->balls[l-1]==c2)l--;
   while(h+1<a->count&&a->balls[h+1]==c2)h++;
   int n=h-l+1;if(n<3)break;
   for(int j=h+1;j<a->count;j++)a->balls[j-n]=a->balls[j];
   a->count-=n;a->head-=n*SPACING;if(a->head<SPACING)a->head=SPACING;
   a->score+=(unsigned)n*20u;join=l;
  }
  if(a->score>a->best){a->best=a->score;a->save_pending=1;}
  win_if_empty(a);
 }
}
static void step(struct app *a,unsigned ms){
 a->ticks+=ms;
 if(a->flash)a->flash=ms>=a->flash?0:a->flash-ms;
 if(a->phase!=RUNNING)return;
 a->step_acc+=ms;
 while(a->step_acc>=40){a->step_acc-=40;a->head++;}
 if(a->remaining>0&&a->count<MAX_BALLS&&(!a->count||a->head-a->count*SPACING>=SPACING)){
  if(!a->count)a->head=SPACING;
  a->balls[a->count++]=(unsigned char)color(a);a->remaining--;
 }
 win_if_empty(a);
 if(a->count>0&&a->head>=total_path()+RADIUS){a->phase=LOST;if(a->lives>0)a->lives--;a->shot_active=0;return;}
 if(!a->shot_active)return;
 a->shot_age+=ms;
 if(a->shot_age>1800){a->shot_active=0;return;}
 /* 235 pixels per second, fixed-point position. */
 a->shot_x+=a->shot_dx*(int)ms*235/1000;
 a->shot_y+=a->shot_dy*(int)ms*235/1000;
 int x=a->shot_x/256,y=a->shot_y/256;
 if(x<10||x>=WIDTH-10||y<40||y>=HEIGHT-14){a->shot_active=0;return;}
 for(int i=0;i<a->count;i++){
  Point p=position(a->head-i*SPACING);
  int dx=x-p.x,dy=y-p.y;
  if(dx*dx+dy*dy<=(RADIUS*2)*(RADIUS*2)){
   /* Insert on the side of the hit ball nearest the incoming shot. */
   Point ahead=position(a->head-(i-1)*SPACING);
   Point behind=position(a->head-(i+1)*SPACING);
   int da=(x-ahead.x)*(x-ahead.x)+(y-ahead.y)*(y-ahead.y);
   int db=(x-behind.x)*(x-behind.x)+(y-behind.y)*(y-behind.y);
   insert_at(a,da<db?i:i+1,a->shot_color);
   a->shot_active=0;return;
  }
 }
}
static int number(const char **p){
 int n=0,sign=1;while(**p==' ')++*p;
 if(**p=='-'){sign=-1;(*p)++;}
 if(**p<'0'||**p>'9')return 10000;
 while(**p>='0'&&**p<='9'){if(n>10000)return 10000;n=n*10+*(*p)++-'0';}
 return n*sign;
}
int app_input(struct app *a,const char *s){
 if(s[0]=='w'&&s[1]==' '){
  const char *p=s+2;int n=number(&p);if(n<-2000||n>2000)return 0;
  a->wheel-=n;int steps=a->wheel/11;a->wheel%=11;
  if(a->phase==RUNNING||a->phase==PAUSED)a->angle=(a->angle+steps%32+32)%32;
  return steps!=0;
 }
 if(!s[0]||s[1]!=' '||!s[2]||s[3]!=' ')return 0;
 const char *p=s+4;int n=number(&p);
 if(s[0]=='k'){
  if(s[2]!='d')return 0;
  if(n==170){
   if(a->phase==PAUSED)a->quit=1;
   else if(a->phase==READY||a->phase==WON||a->phase==LOST)a->quit=1;
   else {a->phase=PAUSED;}
   return 1;
  }
  if(n==218){
   if(a->phase==READY||a->phase==WON||a->phase==LOST){
    if(a->phase==WON&&a->level<LEVEL_COUNT)a->level++;
    else if(a->phase==READY||a->phase==WON||a->lives==0){a->level=1;a->score=0;a->lives=3;}
    begin(a);
   }
   else if(a->phase==PAUSED)a->phase=RUNNING;
   else shoot(a);
   return 1;
  }
  /* Physical buttons forwarded by Q2 Pod: left/right as alternate aim. */
  if(n==105||n==106){int c=a->loaded;a->loaded=a->next_color;a->next_color=c;return 1;}
 }
 if(s[0]=='t'&&s[2]=='d'){
  int y=number(&p);
  if(n<0||n>=WIDTH||y<0||y>=HEIGHT)return 0;
  if(a->phase==READY||a->phase==WON||a->phase==LOST)begin(a);
  else if(a->phase==PAUSED)a->phase=RUNNING;
  else{
   /* Aim toward tap by selecting nearest 32-way ray; tap again to fire. */
   int dx=n-frog.x,dy=y-frog.y;int best=-2147483647,choice=0;
   for(int i=0;i<32;i++){int dot=dx*aim[i].x+dy*aim[i].y;if(dot>best){best=dot;choice=i;}}
   if(choice==a->angle)shoot(a);else a->angle=choice;
  }
  return 1;
 }
 return 0;
}
static const unsigned char font[36][7]={
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
{1,1,1,1,17,17,14},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},
{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
{14,17,17,15,1,2,12}
};
/* Cache original indexed backgrounds once per level. */
static u32 backdrop[WIDTH*HEIGHT];
static int backdrop_level=-1;
static void pixel(u32 *p,unsigned stride,int x,int y,u32 c){
 if(x>=0&&x<WIDTH&&y>=0&&y<HEIGHT)p[x*stride+HEIGHT-1-y]=c;
}
static void rect(u32 *p,unsigned s,int x,int y,int w,int h,u32 c){
 if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}
 if(x+w>WIDTH)w=WIDTH-x;
 if(y+h>HEIGHT)h=HEIGHT-y;
 for(int xx=x;xx<x+w;xx++)for(int yy=y;yy<y+h;yy++)p[xx*s+HEIGHT-1-yy]=c;
}
static void disc(u32 *p,unsigned s,int x,int y,int r,u32 c){
 int rr=r*r;
 for(int dx=-r;dx<=r;dx++)for(int dy=-r;dy<=r;dy++)
  if(dx*dx+dy*dy<=rr)pixel(p,s,x+dx,y+dy,c);
}
static void line(u32 *p,unsigned s,int x,int y,int xx,int yy,int r,u32 c){
 int steps=absi(xx-x)>absi(yy-y)?absi(xx-x):absi(yy-y);
 for(int k=0;k<=steps;k++)disc(p,s,x+(xx-x)*k/(steps?steps:1),y+(yy-y)*k/(steps?steps:1),r,c);
}
/* Native shaded marbles; original sprite decoder is not yet implemented. */
static void jewel(u32 *p,unsigned stride,int cx,int cy,int color){
 static const u32 colors[]={0xffd52b22u,0xff2784d8u,0xffe6c739u,0xff36a34du,0xffa64bc2u};
 if(color<0||color>=5)return;
 disc(p,stride,cx,cy,10,0xff202020u);
 disc(p,stride,cx,cy,9,colors[color]);
 disc(p,stride,cx-3,cy-3,3,0xffeeeeccu);
}
static void label(u32 *p,unsigned st,const char *s,int y,int z,u32 c){
 int n=0;while(s[n])n++;int x=(WIDTH-(n*6-1)*z)/2;
 for(;*s;s++,x+=6*z){
  int g=(*s>='A'&&*s<='Z')?*s-'A':(*s>='0'&&*s<='9')?*s-'0'+26:-1;
  if(g<0)continue;
  for(int row=0;row<7;row++)for(int col=0;col<5;col++)
   if(font[g][row]&(16u>>col))rect(p,st,x+col*z,y+row*z,z,z,c);
 }
}
static void number_label(u32 *p,unsigned st,unsigned number,int y,u32 c){
 char str[12];int k=0;
 do{str[k++]=(char)('0'+number%10);number/=10;}while(number&&k<10);
 char out[12];for(int j=0;j<k;j++)out[j]=str[k-1-j];out[k]=0;
 label(p,st,out,y,2,c);
}
static void prepare_background(void){
 if(backdrop_level==current_level)return;
 backdrop_level=current_level;
 const struct level_asset *l=&levels[current_level];
 rect(backdrop,HEIGHT,0,0,WIDTH,HEIGHT,0xff151810u);
 for(int y=0;y<265;y++)for(int x=0;x<367;x++)
  pixel(backdrop,HEIGHT,x+4,y+43,l->palette[l->image[(y*221/265)*306+x*306/367]]);
}
void app_frame(struct app *a,u32 *p,unsigned stride,unsigned ms){
 step(a,ms);
 prepare_background();
 /* Rectangular copy is far cheaper than 1000s of radius and sqrt tests. */
 for(int x=0;x<WIDTH;x++)
  for(int y=0;y<HEIGHT;y++)p[x*stride+y]=backdrop[x*HEIGHT+y];
 u32 fg=0xfff4f2e9u;
 label(p,stride,"ZUMA",3,2,fg);
 number_label(p,stride,a->score,22,fg);
 if(a->phase!=READY){
  for(int i=a->count-1;i>=0;i--){
   Point pos=position(a->head-i*SPACING);
   jewel(p,stride,pos.x,pos.y,a->balls[i]);
  }
 }
 /* Native frog silhouette rotates with the aiming direction. */
 int fx=frog.x,fy=frog.y,dx=aim[a->angle].x,dy=aim[a->angle].y;
 disc(p,stride,fx,fy,19,0xff173d21u);
 disc(p,stride,fx,fy,16,0xff559b42u);
 disc(p,stride,fx+(-dy*13+dx*9)/256,fy+(dx*13+dy*9)/256,6,0xffb7cf79u);
 disc(p,stride,fx+(dy*13+dx*9)/256,fy+(-dx*13+dy*9)/256,6,0xffb7cf79u);
 line(p,stride,fx,fy,fx+dx*24/256,fy+dy*24/256,4,0xff173d21u);
 jewel(p,stride,fx+dx*13/256,fy+dy*13/256,a->loaded);
 jewel(p,stride,fx-dx*12/256,fy-dy*12/256,a->next_color);
 if(a->shot_active)jewel(p,stride,a->shot_x/256,a->shot_y/256,a->shot_color);
 if(a->flash)disc(p,stride,fx,fy,2,0xfffff5d5u);
 if(a->phase==READY){rect(p,stride,40,272,295,31,0xff151810u);label(p,stride,"CENTER TO START",278,2,fg);}
 else if(a->phase==PAUSED){rect(p,stride,47,268,281,39,0xff151810u);label(p,stride,"PAUSED",273,2,fg);label(p,stride,"CENTER RESUME",291,1,fg);}
 else if(a->phase==LOST){rect(p,stride,40,268,295,39,0xff151810u);label(p,stride,"GAME OVER",275,2,fg);label(p,stride,"CENTER RETRY",294,1,fg);}
 else if(a->phase==WON){rect(p,stride,40,268,295,39,0xff151810u);label(p,stride,"CHAIN CLEARED",275,2,fg);label(p,stride,a->level<LEVEL_COUNT?"CENTER NEXT LEVEL":"CENTER NEW GAME",294,1,fg);}
 
}
int app_animated(const struct app *a){return a->phase==RUNNING||a->flash!=0;}
