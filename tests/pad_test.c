#include "pad.h"
#include "ps.h"
#include <assert.h>
static void expect(Pad *p,uint64_t now,int k,int a,int b,int c){
 PadEvent e;assert(pad_next(p,now,&e));assert(e.kind==k&&e.a==a&&e.b==b&&e.c==c);
}
static void empty(Pad *p,uint64_t now){PadEvent e;assert(!pad_next(p,now,&e));}
int main(void){
 Pad p={0};
 assert(pad_report(&p,"p 1000 0 0 0 0 0 0\n",10));
 expect(&p,10,'n',1,0,0);empty(&p,350009);expect(&p,350010,'n',1,0,0);
 assert(pad_report(&p,"p 0 0 0 0 0 0 0",350020));empty(&p,1000000);
 assert(pad_report(&p,"p 1 0 0 0 0 0 0",1000001));expect(&p,1000001,'k',1,K_CENTRE,0);
 pad_mode(&p,1);
 assert(pad_report(&p,"p 1 0 0 0 0 0 0",1000002));empty(&p,1000002);
 assert(pad_report(&p,"p 0 0 0 0 0 0 0",1000003));
 assert(pad_report(&p,"p 1 32767 -32768 0 0 0 0",1000004));
 expect(&p,1000004,'a',0,32767,-32768);expect(&p,1000004,'k',1,K_CENTRE,0);
 assert(pad_report(&p,"p 1 32767 -32768 0 0 0 0",1000005));empty(&p,1000005);
 assert(pad_report(&p,"p 0 100 100 0 0 0 0",1000006));empty(&p,1000006);
 assert(pad_report(&p,"p 4000 0 0 0 0 0 600",1000007));expect(&p,1000007,'a',0,1,0);expect(&p,1000007,'k',1,K_CENTRE,0);
 assert(pad_report(&p,"p 10 0 0 -20000 0 0 0",1000008));expect(&p,1000008,'a',0,-20000,0);expect(&p,1000008,'k',1,K_PREV,0);
 assert(pad_report(&p,"p 80 0 0 0 0 0 0",1000009));expect(&p,1000009,'k',1,K_RETURN,0);
 pad_mode(&p,0);assert(pad_report(&p,"p 80 0 0 0 0 0 0",1000010));empty(&p,1000010);
 assert(pad_report(&p,"p 100 0 0 0 0 0 0",1000011));empty(&p,1000011);
 assert(!pad_report(&p,"p 1 32768 0 0 0 0 0",1));
 assert(!pad_report(&p,"p 1 -999999999999 0 0 0 0 0",1));
 assert(!pad_report(&p,"p 1 0 0 0 0 -1 0",1));
 assert(!pad_report(&p,"p 1 0 0 0 0 0 1024",1));
 assert(!pad_report(&p,"p 1 0 0 0 0 0 0 extra",1));
 assert(!pad_report(&p,"p 8000 0 0 0 0 0 0",1));
 assert(!pad_report(&p,"p 1 0",1));
 assert(p.buttons==0x100);
 /* Noise between the press and release thresholds must not retrigger. */
 Pad q={0};pad_mode(&q,1);
 assert(pad_report(&q,"p 0 0 0 0 0 0 520",1));expect(&q,1,'k',1,K_CENTRE,0);
 assert(pad_report(&q,"p 0 0 0 0 0 0 490",2));empty(&q,2);
 assert(pad_report(&q,"p 0 0 0 0 0 0 530",3));empty(&q,3);
 assert(pad_report(&q,"p 0 0 0 0 0 0 383",4));empty(&q,4);
 assert(pad_report(&q,"p 0 0 0 0 0 520 520",5));expect(&q,5,'k',1,K_PREV,0);expect(&q,5,'k',1,K_CENTRE,0);
 assert(pad_report(&q,"p 0 0 0 0 0 490 490",6));empty(&q,6);
 assert(pad_report(&q,"p 0 0 0 0 0 530 530",7));empty(&q,7);
 /* Upstream disconnect report clears all latches and pending repeats. */
 assert(pad_report(&q,"p 0 0 0 0 0 0 0",8));empty(&q,8);
 assert(!q.lt&&!q.rt&&!q.left_active&&!q.right_active);
 assert(pad_report(&q,"p 1 20000 0 0 0 0 0",9));
 expect(&q,9,'a',0,20000,0);expect(&q,9,'k',1,K_CENTRE,0);
 /* Minor angular noise is ignored, accumulated movement is not. */
 assert(pad_report(&q,"p 0 20100 100 0 0 0 0",10));empty(&q,10);
 assert(pad_report(&q,"p 0 20000 1000 0 0 0 0",11));expect(&q,11,'a',0,20000,1000);
 assert(pad_report(&q,"p 0 9000 450 0 0 0 0",12));empty(&q,12);assert(q.left_active);
 assert(pad_report(&q,"p 0 7900 0 0 0 0 0",13));empty(&q,13);assert(!q.left_active);
 assert(pad_report(&q,"p 0 9500 0 -20000 0 0 0",14));expect(&q,14,'a',0,-20000,0);
 /* Firing uses the exact current direction, even below angular threshold. */
 assert(pad_report(&q,"p 1 0 0 -20000 10 0 0",15));expect(&q,15,'a',0,-20000,10);expect(&q,15,'k',1,K_CENTRE,0);
 pad_mode(&q,0);
 assert(pad_report(&q,"p 0 0 17000 0 0 0 0",100));expect(&q,100,'n',1,0,0);
 assert(pad_report(&q,"p 0 0 14000 0 0 0 0",200));empty(&q,200);
 expect(&q,350100,'n',1,0,0);
 empty(&q,5000200);empty(&q,6000000);
 assert(pad_report(&q,"p 0 0 0 0 0 0 0",6000001));empty(&q,6000001);
 assert(pad_report(&q,"p 1000 0 0 0 0 0 0",6000002));expect(&q,6000002,'n',1,0,0);
 assert(pad_report(&q,"p 0 0 0 0 0 0 0",6000003));empty(&q,7000000);
 /* Scene switch drops pending edges but remembers held buttons. */
 assert(pad_report(&q,"p 1 0 0 0 0 0 0",7000001));
 pad_mode(&q,1);empty(&q,7000001);
 assert(pad_report(&q,"p 1 0 0 0 0 0 0",7000002));empty(&q,7000002);
 assert(pad_report(&q,"p 0 0 0 0 0 0 0",7000003));
 assert(pad_report(&q,"p 1 0 0 0 0 0 0",7000004));expect(&q,7000004,'k',1,K_CENTRE,0);
 return 0;
}
