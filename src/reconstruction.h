#ifndef ZUMA_RECONSTRUCTION_H
#define ZUMA_RECONSTRUCTION_H
#include <stdint.h>
#define RECON_W 320
#define RECON_H 240
#define COIN_SIDE 20
#define COIN_FRAMES 8
#define BLAST_FRAMES 10
#define BLAST_SIDE 64
#define BLAST_SLOTS 4
/* Reconstructed fallback art, not extracted from the original game. */
void recon_temple(uint32_t *out);
/* First temple's missing pink masonry facade, drawn over the landscape. */
void recon_first_shrine(uint32_t *out);
/* Door bank state: normal, illuminated, dark. Temple 13 has no mapped door. */
unsigned recon_door_state(unsigned temple,unsigned door,int lit);
/* Original black-backed glow sprites use saturating additive RGB. */
uint32_t recon_glow(uint32_t dst,uint32_t src);
int recon_blast_frame(float age);
void recon_coins(uint32_t out[COIN_FRAMES][COIN_SIDE*COIN_SIDE]);
#endif
