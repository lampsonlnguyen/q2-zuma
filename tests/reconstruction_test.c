#include "reconstruction.h"
#include <assert.h>
#include <string.h>
static uint32_t scene[RECON_W*RECON_H],again[RECON_W*RECON_H];
static uint32_t coins[COIN_FRAMES][COIN_SIDE*COIN_SIDE];
int main(void){
 recon_temple(scene);recon_temple(again);
 assert(!memcmp(scene,again,sizeof scene));
 unsigned different=0;
 for(unsigned i=0;i<RECON_W*RECON_H;i++){
  assert(scene[i]>>24==255);
  different+=scene[i]!=scene[0];
 }
 assert(different>RECON_W*RECON_H/2);
 assert(scene[100*RECON_W+180]!=scene[100*RECON_W+8]);
 uint32_t outside=scene[128*RECON_W+160],center=scene[170*RECON_W+160];
 recon_first_shrine(scene);recon_first_shrine(again);
 assert(!memcmp(scene,again,sizeof scene));
 assert(scene[128*RECON_W+160]==outside);
 assert(scene[170*RECON_W+160]!=center);
 for(unsigned i=0;i<RECON_W*RECON_H;i++)assert(scene[i]>>24==255);
 assert(recon_door_state(1,0,1)==1&&recon_door_state(1,0,0)==0);
 assert(recon_door_state(1,1,1)==2);
 assert(recon_door_state(2,0,1)==0&&recon_door_state(2,1,1)==1);
 assert(recon_door_state(12,2,1)==1&&recon_door_state(13,2,1)==2);
 assert(recon_glow(0xff102030,0xff000000)==0xff102030);
 assert(recon_glow(0xff102030,0x00ffffff)==0xff102030);
 assert(recon_glow(0xfff02030,0xff204080)==0xffff60b0);
 assert(recon_glow(0xff000000,0x80ff8000)==0xff804000);
 assert(recon_blast_frame(0)==0&&recon_blast_frame(0.499f)==9);
 assert(recon_blast_frame(-1)==-1&&recon_blast_frame(0.5f)==-1);
 recon_coins(coins);
 unsigned wide=0,narrow=0;
 for(unsigned f=0;f<COIN_FRAMES;f++){
  assert(coins[f][0]==0);
  assert(coins[f][10*COIN_SIDE+10]>>24==255);
  for(unsigned i=0;i<COIN_SIDE*COIN_SIDE;i++){
   unsigned alpha=coins[f][i]>>24;
   assert(alpha==0||alpha==255);
   if(f==0&&alpha)wide++;
   if(f==3&&alpha)narrow++;
  }
 }
 assert(wide>150&&narrow>0&&narrow<wide/2);
 return 0;
}
