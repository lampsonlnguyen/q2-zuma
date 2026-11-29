#include "pad.h"
#include "ps.h"

enum { A=1,B=2,X=4,Y=8,LB=16,RB=32,VIEW=64,MENU=128,
 UP=0x800,DOWN=0x1000,LEFT=0x2000,RIGHT=0x4000 };
enum { DEAD=10000, DEAD_RELEASE=8000, MENU_DEAD=16000, MENU_RELEASE=12000,
 TRIGGER_PRESS=512, TRIGGER_RELEASE=384, REPEAT_LIMIT_US=5000000 };
static int space(char c){return c==' '||c=='\t'||c=='\n'||c=='\r';}
static int num(const char **s,int base,int signed_value,unsigned max,int *out){
 const char *p=*s;
 if(!space(*p))return 0;
 while(space(*p))p++;
 int negative=0;
 if(signed_value&&(*p=='-'||*p=='+'))negative=*p++=='-';
 unsigned v=0;int digits=0;
 for(;;p++){
  unsigned d=*p>='0'&&*p<='9'?(unsigned)(*p-'0'):
    *p>='a'&&*p<='f'?(unsigned)(*p-'a'+10):
    *p>='A'&&*p<='F'?(unsigned)(*p-'A'+10):99;
  if(d>=(unsigned)base)break;
  if(d>max||v>(max-d)/(unsigned)base)return 0;
  v=v*(unsigned)base+d;digits++;
 }
 if(!digits||(*p&&!space(*p)))return 0;
 *s=p;*out=negative?-(int)v:(int)v;return 1;
}
static void emit(Pad *p,int k,int a,int b,int c){
 if(p->count<sizeof p->pending/sizeof p->pending[0])p->pending[p->count++]=(PadEvent){k,a,b,c};
}
static int direction(unsigned b,int x,int y,int old){
 if(b&UP)return -1;
 if(b&DOWN)return 1;
 if(b&LEFT)return -1;
 if(b&RIGHT)return 1;
 if(y<-(old<0?MENU_RELEASE:MENU_DEAD))return -1;
 if(y>(old>0?MENU_RELEASE:MENU_DEAD))return 1;
 if(x<-(old<0?MENU_RELEASE:MENU_DEAD))return -1;
 if(x>(old>0?MENU_RELEASE:MENU_DEAD))return 1;
 return 0;
}
static int active(int x,int y,int held){
 /* Each square fits signed int; the sum must be unsigned. */
 unsigned threshold=held?DEAD_RELEASE:DEAD;
 return (unsigned)(x*x)+(unsigned)(y*y)>threshold*threshold;
}
static void aim(const Pad *p,unsigned b,int lx,int ly,int rx,int ry,int *x,int *y){
 if(p->left_active){*x=lx;*y=ly;}
 else if(p->right_active){*x=rx;*y=ry;}
 else {*x=((b&RIGHT)!=0)-((b&LEFT)!=0);*y=((b&DOWN)!=0)-((b&UP)!=0);}
}
/* Compare against the last emitted aim, not the last noisy report.
 * Roughly one degree of angular hysteresis, without trig or 64-bit math.
 * D-pad vectors are expanded before scaling; 1024-unit products fit int. */
static int aim_changed(int x,int y,int ox,int oy){
 if(!ox&&!oy)return 1;
 if(x>=-1&&x<=1&&y>=-1&&y<=1){x*=16384;y*=16384;}
 if(ox>=-1&&ox<=1&&oy>=-1&&oy<=1){ox*=16384;oy*=16384;}
 x/=32;y/=32;ox/=32;oy/=32;
 int dot=x*ox+y*oy,cross=x*oy-y*ox;
 if(cross<0)cross=-cross;
 return dot<=0||cross*50>dot;
}
void pad_mode(Pad *p,int game){
 game=!!game;
 if(p->game==game)return;
 p->game=game;p->count=p->index=0;p->repeat_at=p->repeat_until=0;
 p->aim_x=p->aim_y=0;
 /* Do not carry menu movement or action presses into another scene.
  * Button edges remain based on the last report, not reset to zero. */
 p->dir=direction(p->buttons,p->lx,p->ly,p->dir);
}
int pad_report(Pad *p,const char *s,uint64_t now){
 int b,lx,ly,rx,ry,lt,rt;
 if(!s||*s++!='p'||!num(&s,16,0,0x7fff,&b)||
    !num(&s,10,1,32768,&lx)||!num(&s,10,1,32768,&ly)||
    !num(&s,10,1,32768,&rx)||!num(&s,10,1,32768,&ry)||
    !num(&s,10,0,1023,&lt)||!num(&s,10,0,1023,&rt))return 0;
 while(space(*s))s++;
 if(*s||lx>32767||ly>32767||rx>32767||ry>32767)return 0;
 unsigned buttons=(unsigned)b,edge=buttons&~p->buttons;
 /* Store trigger latch states rather than raw values. Hysteresis prevents
  * noisy analog reports around the press threshold from repeating actions. */
 int rt_down=rt>=(p->rt?TRIGGER_RELEASE:TRIGGER_PRESS);
 int lt_down=lt>=(p->lt?TRIGGER_RELEASE:TRIGGER_PRESS);
 int fire=(edge&A)||(rt_down&&!p->rt);
 int swap=(edge&(X|LB|RB))||(lt_down&&!p->lt);
 p->count=p->index=0;
 p->left_active=active(lx,ly,p->left_active);
 p->right_active=active(rx,ry,p->right_active);
 if(p->game){
  int x,y;
  aim(p,buttons,lx,ly,rx,ry,&x,&y);
  /* Apply aim first, including when shooting from a held direction.
   * Releasing a stick leaves the frog pointing at its last target. */
  if((x||y)&&(fire||aim_changed(x,y,p->aim_x,p->aim_y))){
   emit(p,'a',0,x,y);p->aim_x=x;p->aim_y=y;
  }
  if(!x&&!y)p->aim_x=p->aim_y=0;
  if(edge&(B|VIEW|Y|MENU))emit(p,'k',1,K_RETURN,0);
  else {
   if(swap)emit(p,'k',1,K_PREV,0);
   if(fire)emit(p,'k',1,K_CENTRE,0);
  }
 }else{
  int dir=direction(buttons,lx,ly,p->dir);
  if(dir!=p->dir){
   p->repeat_at=dir?now+350000u:0;
   if(dir)emit(p,'n',dir,0,0);
  }
  /* Devices reports changes, not guaranteed heartbeats. Do not infer
   * disconnect from silence. Bound automatic repeats after the last valid
   * directional report so a lost neutral packet cannot scroll forever.
   * A direction change or release/repress starts a new repeat sequence. */
  p->repeat_until=dir?now+REPEAT_LIMIT_US:0;
  p->dir=dir;
  if(edge&(B|VIEW))emit(p,'k',1,K_RETURN,0);
  else if(edge&A)emit(p,'k',1,K_CENTRE,0);
  else if(edge&(Y|MENU))emit(p,'k',1,K_PLAY,0);
  else if(edge&LB)emit(p,'k',1,K_PREV,0);
  else if(edge&RB)emit(p,'k',1,K_NEXT,0);
 }
 /* Xbox/Guide is deliberately ignored here: Devices forwards Return to
  * the firmware, including the firmware's hold-to-exit behavior. */
 p->buttons=buttons;p->lx=lx;p->ly=ly;p->rx=rx;p->ry=ry;p->lt=lt_down;p->rt=rt_down;
 return 1;
}
int pad_next(Pad *p,uint64_t now,PadEvent *out){
 if(p->index<p->count){*out=p->pending[p->index++];return 1;}
 if(!p->game&&p->repeat_at&&now>=p->repeat_until)p->repeat_at=0;
 if(!p->game&&p->dir&&p->repeat_at&&now>=p->repeat_at){
  p->repeat_at=now+120000u;*out=(PadEvent){'n',p->dir,0,0};return 1;
 }
 return 0;
}
