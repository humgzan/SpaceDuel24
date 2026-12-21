/**
 * @file st7796.h
 * @brief ST7796 commands and pixel transfers. Public interface.
 * @details See the paired source for hardware behavior and timing.
 * @note AI-assisted documentation and refactoring. See docs/contributions.md.
 */
#ifndef SIQI_ST7796_H
#define SIQI_ST7796_H
#include <stdint.h>
#define SIQI_LCD_WIDTH  320u /**< Portrait width in pixels. */
#define SIQI_LCD_HEIGHT 480u /**< Portrait height in pixels. */
/**
 * @brief Initialize the ST7796 controller.
 * @pre Initialize the TFT pins and SPI1 first.
 * @details Resets the panel and enables RGB565 output.
 */
void Siqi_ST7796_Init(void);
/* Optional foreground callback during pixel transfers. The LCD remains
 * selected. The callback must leave SPI and all LCD pins untouched. */
/**
 * @brief Install an optional foreground service hook.
 * @param[in] service Foreground callback or NULL to disable. Never draw from this hook.
 * @details Registers the callback. The LCD may remain selected during a call. Avoid drawing,
 *         SPI access and LCD pin changes in the callback.
 */
void Siqi_ST7796_SetService(void (*service)(void));
/* Also poll during long stretches of pixel comparison without bus traffic. */
/**
 * @brief Run the registered service hook.
 * @details Calls the registered callback once if present. The renderer also calls it while
 *         comparing pixels.
 */
void Siqi_ST7796_Service(void);

/**
 * @brief Fill a clipped rectangle.
 * @param[in] x Left edge in pixels.
 * @param[in] y Top edge in pixels.
 * @param[in] w Width in pixels.
 * @param[in] h Height in pixels.
 * @param[in] rgb565 Packed RGB565 color.
 * @details Clips the right and bottom edges. Skips empty rectangles and off-screen origins.
 *         Services the callback after groups of up to 192 pixels.
 */
void Siqi_ST7796_FillRect(uint16_t x, uint16_t y, uint16_t w,
                          uint16_t h, uint16_t rgb565);

/**
 * @brief Fill the entire display.
 * @param[in] rgb565 Packed RGB565 color.
 * @details Fills the panel using the rectangle routine.
 */
void Siqi_ST7796_FillScreen(uint16_t rgb565);
/* 16x16 RGB565 bitmap, white is intentionally opaque. */
/**
 * @brief Draw an opaque sprite.
 * @param[in] x Left edge in pixels.
 * @param[in] y Top edge in pixels.
 * @param[in] sprite Opaque 16 by 16 bitmap.
 * @param[in] scale Integer scale from 1 to 10.
 * @details Draws an opaque square with sides of 16 x scale pixels. Services each output row.
 *         Skips null sprites, invalid scales and partial fits.
 */
void Siqi_ST7796_DrawSprite16(uint16_t x, uint16_t y,
                              const uint16_t sprite[16][16], uint8_t scale);
#endif
