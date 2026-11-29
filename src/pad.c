#include "pad.h"
#include "ps.h"

enum { A=1,B=2,X=4,Y=8,LB=16,RB=32,VIEW=64,MENU=128,
 UP=0x800,DOWN=0x1000,LEFT=0x2000,RIGHT=0x4000 };
enum { DEAD=10000, MENU_DEAD=16000, TRIGGER_PRESS=512, TRIGGER_RELEASE=384 };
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
static int direction(unsigned b,int x,int y){
 if(b&UP)return -1;
 if(b&DOWN)return 1;
 if(b&LEFT)return -1;
 if(b&RIGHT)return 1;
 if(y<-MENU_DEAD)return -1;
 if(y>MENU_DEAD)return 1;
 if(x<-MENU_DEAD)return -1;
 if(x>MENU_DEAD)return 1;
 return 0;
}
static int active(int x,int y){
 /* Products and their sum stay within signed int even at -32768. */
 return (unsigned)(x*x)+(unsigned)(y*y)>DEAD*DEAD;
}
static void aim(unsigned b,int lx,int ly,int rx,int ry,int *x,int *y){
 if(active(lx,ly)){*x=lx;*y=ly;}
 else if(active(rx,ry)){*x=rx;*y=ry;}
 else {*x=((b&RIGHT)!=0)-((b&LEFT)!=0);*y=((b&DOWN)!=0)-((b&UP)!=0);}
}
void pad_mode(Pad *p,int game){
 game=!!game;
 if(p->game==game)return;
 p->game=game;p->count=p->index=0;p->repeat_at=0;
 /* Do not carry menu movement or action presses into another scene.
  * Button edges remain based on the last report, not reset to zero. */
 p->dir=direction(p->buttons,p->lx,p->ly);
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
 if(p->game){
  int x,y,ox,oy;
  aim(buttons,lx,ly,rx,ry,&x,&y);
  aim(p->buttons,p->lx,p->ly,p->rx,p->ry,&ox,&oy);
  /* Apply aim first, including when shooting from a held direction.
   * Releasing a stick leaves the frog pointing at its last target. */
  if((x||y)&&(x!=ox||y!=oy||fire))emit(p,'a',0,x,y);
  if(edge&(B|VIEW|Y|MENU))emit(p,'k',1,K_RETURN,0);
  else {
   if(swap)emit(p,'k',1,K_PREV,0);
   if(fire)emit(p,'k',1,K_CENTRE,0);
  }
 }else{
  int dir=direction(buttons,lx,ly);
  if(dir!=p->dir){
   p->repeat_at=dir?now+350000u:0;
   if(dir)emit(p,'n',dir,0,0);
  }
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
 if(!p->game&&p->dir&&p->repeat_at&&now>=p->repeat_at){
  p->repeat_at=now+120000u;*out=(PadEvent){'n',p->dir,0,0};return 1;
 }
 return 0;
}
