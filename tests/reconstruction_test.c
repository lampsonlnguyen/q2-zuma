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
