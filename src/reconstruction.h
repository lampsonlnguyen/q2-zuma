#ifndef ZUMA_RECONSTRUCTION_H
#define ZUMA_RECONSTRUCTION_H
#include <stdint.h>
#define RECON_W 320
#define RECON_H 240
#define COIN_SIDE 20
#define COIN_FRAMES 8
/* Reconstructed fallback art, not extracted from the original game. */
void recon_temple(uint32_t *out);
void recon_coins(uint32_t out[COIN_FRAMES][COIN_SIDE*COIN_SIDE]);
#endif
