#include "reconstruction.h"

static unsigned noise(int x,int y){
 uint32_t n=(uint32_t)x*374761393u+(uint32_t)y*668265263u;
 n=(n^(n>>13))*1274126177u;
 return n^(n>>16);
}
static unsigned clamp_channel(int x){return x<0?0u:x>255?255u:(unsigned)x;}
static uint32_t shade(uint32_t rgb,int amount){
 unsigned r=clamp_channel((int)(rgb>>16&255)+amount);
 unsigned g=clamp_channel((int)(rgb>>8&255)+amount);
 unsigned b=clamp_channel((int)(rgb&255)+amount);
 return 0xff000000u|(r<<16)|(g<<8)|b;
}
static uint32_t mix(uint32_t a,uint32_t b,unsigned t){
 if(t>255)t=255;
 unsigned r=((a>>16&255)*(255-t)+(b>>16&255)*t)/255;
 unsigned g=((a>>8&255)*(255-t)+(b>>8&255)*t)/255;
 unsigned blue=((a&255)*(255-t)+(b&255)*t)/255;
 return 0xff000000u|r<<16|g<<8|blue;
}
static int abs_i(int x){return x<0?-x:x;}

/* A compact, deterministic low-resolution landscape reconstruction.
 * The original recording shows a turquoise waterfall in a jungle valley,
 * stepped ruins on both banks, and the shrine in the foreground. The shrine,
 * leaves and doors are composited from the player's IPG by game.c. */
void recon_temple(uint32_t *out){
 for(int y=0;y<RECON_H;y++)for(int x=0;x<RECON_W;x++){
  unsigned n=noise(x,y),coarse=noise(x/6,y/5);
  int grain=(int)(n%17)-8;
  int ridge=53+(int)(noise(x/13,11)%17)+(int)(noise(x/4,7)%7);
  uint32_t rgb=mix(0x2265ac,0xf6c3a1,(unsigned)(y<68?y*255/68:255));
  if(y>=ridge)rgb=shade(0x23587f,(int)(coarse%26)-13);
  if(y>=82+(int)(noise(x/9,23)%11))rgb=shade(0x236e72,(int)(coarse%31)-15);
  /* Distant pool, waterfall, and ripples. */
  if(y>=88){
   rgb=shade(mix(0x18719e,0x2bb4ba,(unsigned)((y-88)*255/135)),grain);
   if(y<144&&x>=174+(y-88)/10&&x<=190+(y-88)/8)
    rgb=shade(0x5fd5d8,(int)(noise(x,0)%38)-15+grain);
   if(y>=120&&((y+(int)(noise(x/17,y/4)%4))%7)==0)
    rgb=mix(rgb,0x8ad4c3,45u+(n%45));
  }
  /* Ruin terraces slope down toward the pool; mortar and stone variation
   * are generated at pixel resolution rather than using a screenshot. */
  int side=x<160?x:319-x;
  int course=(y-64)/12;
  int edge=53+(course>0?course*4:0)+(int)(noise(19,course)%8);
  if(edge>126)edge=126;
  if(y>=64&&y<191&&side<edge){
   int brick=(side+(course&1)*9)/19;
   int seam=(y-64)%12;
   uint32_t stone=mix(0x70564d,0xa28369,noise(brick,course)%160);
   if(seam==0||seam==11||((side+(course&1)*9)%19)==0)stone=0x433d39;
   else if(seam==1)stone=mix(stone,0xd6ad8c,90);
   if((coarse%13)<3||((side+course*3)%25<4&&seam>5))
    stone=mix(stone,0x365c35,160);
   rgb=shade(stone,grain);
  }
  /* Tree silhouettes with organic, stippled canopies. */
  int trunk=117+(y-86)/12;
  if(y>=35&&y<=107&&abs_i(x-trunk)<(y>75?3:2))
   rgb=shade(0x604839,grain);
  int cx=x-119,cy=y-34;
  int canopy=cx*cx*4+cy*cy*17;
  if(canopy<2500+(int)(noise(x/3,y/3)%1100))
   rgb=shade(mix(0x174b3d,0x71934d,coarse%170),grain);
  if(y>=52&&y<=103&&abs_i(x-(202-(y-52)/10))<2)
   rgb=shade(0x594737,grain);
  cx=x-202;cy=y-48;
  if(cx*cx*5+cy*cy*21<1300+(int)(noise(x/3,y/3)%600))
   rgb=shade(mix(0x275a45,0x83a75a,coarse%150),grain);
  /* Foreground jungle, leaving a central opening for the original shrine. */
  int floor=172+(int)(noise(x/9,39)%13)-(abs_i(x-160)/7);
  if(y>=floor){
   int leaf=(int)(noise(x/4,y/3)%100);
   rgb=shade(mix(0x143e30,0x65934b,(unsigned)(leaf*2)),grain);
   if((x+y*2)%11==0)rgb=mix(rgb,0x86a455,85);
  }
  out[y*RECON_W+x]=rgb;
 }
}

/* A small gold medallion with an embossed square face, beveled border and
 * eight projected widths for a spin. Transparent edges are intentional. */
void recon_coins(uint32_t out[COIN_FRAMES][COIN_SIDE*COIN_SIDE]){
 static const int widths[COIN_FRAMES]={17,14,8,4,4,8,14,17};
 for(int f=0;f<COIN_FRAMES;f++)for(int y=0;y<COIN_SIDE;y++)for(int x=0;x<COIN_SIDE;x++){
  int xx=2*x-19,yy=2*y-19,w=widths[f];
  uint32_t c=0;
  if(xx*xx*289+yy*yy*w*w<=289*w*w){
   int px=xx*17/w,r=px*px+yy*yy;
   int light=(-px-yy)/2;
   if(w<=4)c=shade(0xc18b20,light*3);
   else if(r>=225)c=shade(0x84601a,light*4);
   else if(r>=169)c=shade(0xe8bc4a,light*3);
   else {
    c=shade(0xc99a2e,light*2);
    /* Reference screenshot has a small carved face in the center. */
    if(abs_i(px)<=9&&abs_i(yy)<=10){
     if(abs_i(px)>=7||abs_i(yy)>=8)c=shade(0x9a6916,light);
     else if(yy<=-3&&abs_i(px)>=3)c=0xff765014u;
     else if(abs_i(px)<=2&&yy<=3)c=0xfff4d679u;
     else if(yy>=4&&abs_i(px)<=5)c=0xff805619u;
    }
   }
  }
  out[f][y*COIN_SIDE+x]=c;
 }
}

/* The supplied first-temple footage shows a pink/brown stone facade with
 * three openings, stepped plinth, and arched middle entrance.  Unlike the
 * later green shrine, its background facade was not recovered in the IPG.
 * Draw the missing masonry only; the door overlays come from the IPG. */
void recon_first_shrine(uint32_t *out){
 for(int y=129;y<212;y++)for(int x=91;x<231;x++){
  int edge=12;
  if(y>=191)edge=(211-y)/2;
  if(y<142)edge=17;
  if(x<91+edge||x>=231-edge)continue;
  int course=(y-129)/7;
  int bx=(x+(course&1)*12)/24;
  int grain=(int)(noise(x,y)%15)-7;
  uint32_t rgb=shade(mix(0x77504e,0xd59a88,noise(bx,course)%170),grain);
  if(y>=191){
   int row=(y-191)%5;
   rgb=shade(0xaa7064,grain+(row==0?35:row==4?-35:0));
  }else if(y<=141){
   rgb=shade(0xbd897e,grain+((y-129)%6==0?25:-8));
  }else if((y-129)%7==0||(x+(course&1)*12)%24==0){
   rgb=shade(0x553a3b,grain);
  }else if((y-129)%7==1){
   rgb=shade(0xd7a294,grain);
  }
  /* Dark recessed door openings; their exact silhouettes are supplied
   * by the decoded original overlays. */
  if((x>=111&&x<138&&y>=158&&y<187)||
     (x>=147&&x<173&&y>=145&&y<187)||
     (x>=184&&x<210&&y>=159&&y<187))
   rgb=shade(0x34262a,grain);
  out[y*RECON_W+x]=rgb;
 }
}
unsigned recon_door_state(unsigned temple,unsigned door,int lit){
 if(temple<1||temple>12||door>=3)return 2;
 unsigned selected=(temple-1)%3;
 return door>selected?2u:door==selected&&lit?1u:0u;
}
uint32_t recon_glow(uint32_t dst,uint32_t src){
 unsigned a=src>>24;
 uint32_t out=dst&0xff000000u;
 for(unsigned shift=0;shift<24;shift+=8){
  unsigned v=((dst>>shift)&255)+(((src>>shift)&255)*a+127)/255;
  if(v>255)v=255;
  out|=(uint32_t)v<<shift;
 }
 return out;
}
int recon_blast_frame(float age){
 return age>=0&&age<0.5f?(int)(age*20.0f):-1;
}
