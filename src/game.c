/* Native Zuma prototype: original level art and track read directly from IPG. */
#include "ps.h"
#include "ro.h"
#include <stdlib.h>
#include <string.h>
#define MAX_PATH 4096
#define MAX_BALL 96
typedef struct {float x,y;} P;
static P path[MAX_PATH],frog;
static int pn;
static uint32_t bg[VIEW_W*VIEW_H];
static const uint32_t colors[]={0xd52b22,0x2784d8,0xe6c739,0x36a34d,0xa64bc2};
static unsigned seed=1234567;
static unsigned random_color(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed%5;}
static int le16s(const uint8_t *p){unsigned v=p[0]|((unsigned)p[1]<<8);return v>=32768?(int)v-65536:(int)v;}
static int load(Zip *z,int level){
 static const unsigned ids[]={3512,3518,3508};
 unsigned n,m,w,h;uint32_t pal[256];const uint8_t *pix;Resource art,track,center;
 uint8_t *a=zip_read(z,"zuma_levels_0a.ro",&n),*g=zip_read(z,"zuma_game.ro",&m);
 int ok=a&&g&&ro_get(a,n,"aPLN",(unsigned)level+1,&art)&&ro_plane(art,&w,&h,pal,&pix)&&w==306&&h==221&&ro_get(g,m,"aLLL",ids[level],&track)&&ro_get(g,m,"aLLL",ids[level]+51,&center)&&center.size==4&&track.size%4==0;
 if(ok){
  memset(bg,0,sizeof bg);
  for(int y=0;y<265;y++)for(int x=0;x<367;x++)bg[(y+43)*VIEW_W+x+4]=pal[pix[(y*221/265)*306+x*306/367]];
  frog=(P){le16s(center.data)*1.2f+4,le16s(center.data+2)*1.2f+43};
  pn=0;
  for(unsigned i=0;i+7<track.size;i+=4){
   P p={le16s(track.data+i)*3.6f/256+4,le16s(track.data+i+2)*3.6f/256+43};
   P q={le16s(track.data+i+4)*3.6f/256+4,le16s(track.data+i+6)*3.6f/256+43};
   float dx=q.x-p.x,dy=q.y-p.y;
   int steps=(int)(fsqrt(dx*dx+dy*dy)+0.5f);
   if(steps>12){ok=0;break;}
   for(int j=0;j<steps&&pn<MAX_PATH;j++)path[pn++]=(P){p.x+dx*j/steps,p.y+dy*j/steps};
  }
  if(pn<300)ok=0;
 }
 free(a);free(g);return ok;
}
static P pos(float d){return path[clampi((int)d,0,pn-1)];}
static void marble(int x,int y,int c){disc(x,y,10,0x252018,256);disc(x,y,9,colors[c],256);disc(x-3,y-3,3,0xffffdd,220);}
static void wait_key(void){while(!quit_asked()){int k,a,b,c;if(next_event(&k,&a,&b,&c)&&k=='k'&&a&&(b==K_RETURN||b==K_CENTRE))return;sleep_us(20000);}}
int game_main(void){
 Zip *z=zip_open("Zuma 1.0.ipg");
 if(!z){message("ZUMA","Put Zuma 1.0.ipg inside the .zuma folder.");wait_key();return 1;}
 for(int level=0;level<3&&!quit_asked();level++){
  if(!load(z,level)){message("ZUMA","Unsupported level resources. See zuma.log.");wait_key();zip_close(z);return 1;}
  unsigned char balls[MAX_BALL];int count=14,remaining=40,loaded=(int)random_color(),next=(int)random_color(),shot=0,sc=0,paused=0;
  float head=280,angle=0;P projectile={0,0},vel={0,0};
  for(int i=0;i<count;i++)balls[i]=(unsigned char)random_color();
  uint64_t last=now_us();
  while(!quit_asked()){
   int k,a,b,c;
   while(next_event(&k,&a,&b,&c)){
    if(k=='w')angle-=a*TAU/200;
    if(k=='k'&&a){
     if(b==K_RETURN){if(paused){zip_close(z);return 0;}paused=1;}
     if(b==K_PLAY)paused=!paused;
     if(b==K_PREV||b==K_NEXT){int t=loaded;loaded=next;next=t;}
     if(b==K_CENTRE){if(paused)paused=0;else if(!shot){shot=1;projectile=frog;vel=(P){fcos(angle)*260,fsin(angle)*260};sc=loaded;loaded=next;next=(int)random_color();}}
    }
    if(k=='t'&&a=='d')angle=fatan2(c-frog.y,b-frog.x);
   }
   angle=wrap_pi(angle);
   uint64_t now=now_us();float dt=clampf((float)(now-last)/1000000,0,0.05f);last=now;
   if(!paused){
    head+=dt*26;
    if(remaining&&count<MAX_BALL&&head-count*20>=20){balls[count++]=(unsigned char)random_color();remaining--;}
    if(count&&head>=pn){message("ZUMA","Game over. Centre to exit.");wait_key();zip_close(z);return 0;}
    if(shot){
     projectile.x+=vel.x*dt;projectile.y+=vel.y*dt;
     if(projectile.x<4||projectile.x>=371||projectile.y<43||projectile.y>=308)shot=0;
     for(int i=0;shot&&i<count;i++){
      P p=pos(head-i*20);float dx=p.x-projectile.x,dy=p.y-projectile.y;
      if(dx*dx+dy*dy>400)continue;
      shot=0;if(count==MAX_BALL)break;
      memmove(balls+i+1,balls+i,(unsigned)(count-i));balls[i]=(unsigned char)sc;count++;
      int lo=i,hi=i;while(lo&&balls[lo-1]==sc)lo--;while(hi+1<count&&balls[hi+1]==sc)hi++;
      if(hi-lo>=2){int n=hi-lo+1;memmove(balls+lo,balls+hi+1,(unsigned)(count-hi-1));count-=n;head=clampf(head-n*20,20,MAX_PATH);}
     }
    }
    if(!count){if(!remaining)break;head=20;balls[count++]=(unsigned char)random_color();remaining--;}
   }
   memcpy(fb,bg,sizeof bg);
   for(int i=count-1;i>=0;i--){P p=pos(head-i*20);marble((int)p.x,(int)p.y,balls[i]);}
   int fx=(int)frog.x,fy=(int)frog.y;disc(fx,fy,18,0x285f35,256);disc(fx,fy,14,0x72a34a,256);
   marble(fx+(int)(fcos(angle)*12),fy+(int)(fsin(angle)*12),loaded);
   marble(fx-(int)(fcos(angle)*12),fy-(int)(fsin(angle)*12),next);
   if(shot)marble((int)projectile.x,(int)projectile.y,sc);
   if(paused)darken(120);
   present(fb);sleep_us(25000);
  }
 }
 zip_close(z);return 0;
}
