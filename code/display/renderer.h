#ifndef SPACE_DUEL_RENDERER_H
#define SPACE_DUEL_RENDERER_H
#include <stdint.h>
/* This API owns graphics ONLY; Jason owns game state, damage and timing. */
#define RENDERER_PLAYER1 1u
#define RENDERER_PLAYER2 2u
#define RENDERER_MAX_HEARTS 3u
/* Screen is 320x480 portrait; P2 top, P1 bottom. */
void Renderer_Init(void);
void Renderer_SetHearts(uint8_t player, uint8_t remaining); /* 0..3 */
void Renderer_SetEnergy(uint8_t player, uint8_t energy);  /* 0..100 */
void Renderer_SetTimer(uint8_t seconds); /* 0..99; P2 rotated 180 */
void Renderer_DrawShip(uint8_t player,uint16_t x,uint16_t y);
void Renderer_DrawBullet(uint8_t player,uint16_t x,uint16_t y);
void Renderer_ClearBullet(uint16_t x,uint16_t y);
/* This stage doesn't yet implement dirty-rectangle moving sprites/effects. */
#endif
