#ifndef SIQI_ST7796_H
#define SIQI_ST7796_H
#include <stdint.h>
#define SIQI_LCD_WIDTH  320u
#define SIQI_LCD_HEIGHT 480u
/* Call Siqi_PinsInit and Siqi_SPI_Init before Siqi_ST7796_Init. */
void Siqi_ST7796_Init(void);
void Siqi_ST7796_FillRect(uint16_t x, uint16_t y, uint16_t w,
                          uint16_t h, uint16_t rgb565);
void Siqi_ST7796_FillScreen(uint16_t rgb565);
/* 16x16 RGB565 bitmap, white is intentionally opaque. */
void Siqi_ST7796_DrawSprite16(uint16_t x, uint16_t y,
                              const uint16_t sprite[16][16], uint8_t scale);
#endif
