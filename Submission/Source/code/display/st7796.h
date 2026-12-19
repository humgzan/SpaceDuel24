/**
 * @file st7796.h
 * @brief Declare the RGB565 panel interface and foreground callback.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Display: Siqi Chen.
 * OpenAI Codex assisted with integration, formatting and comments.
 * Reference: Sitronix ST7796S controller data sheet.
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

/**
 * @brief Install an optional foreground service hook.
 * @param[in] service Short callback or NULL to disable it.
 * @warning While selected, leave SPI and LCD pins alone. Never draw here.
 */
void Siqi_ST7796_SetService(void (*service)(void));

/**
 * @brief Run the registered callback once, if present.
 */
void Siqi_ST7796_Service(void);

/**
 * @brief Fill a clipped rectangle.
 * @param[in] x Left edge in pixels.
 * @param[in] y Top edge in pixels.
 * @param[in] w Width in pixels.
 * @param[in] h Height in pixels.
 * @param[in] rgb565 Packed RGB565 color.
 * @details Clips the right and bottom edges. Skips empty rectangles and
 *     off-screen origins. Services the callback after groups of up to 192
 *     pixels.
 */
void Siqi_ST7796_FillRect(uint16_t x, uint16_t y, uint16_t w,
                          uint16_t h, uint16_t rgb565);

/**
 * @brief Fill the entire display.
 * @param[in] rgb565 Packed RGB565 color.
 */
void Siqi_ST7796_FillScreen(uint16_t rgb565);

/**
 * @brief Draw an opaque sprite.
 * @param[in] x Left edge in pixels.
 * @param[in] y Top edge in pixels.
 * @param[in] sprite 16 by 16 RGB565 pixels. White is opaque.
 * @param[in] scale Integer scale from 1 to 10.
 * @details Skip null sprites, invalid scales and partial fits.
 *          Run the service callback after each output row.
 */
void Siqi_ST7796_DrawSprite16(uint16_t x, uint16_t y,
                              const uint16_t sprite[16][16], uint8_t scale);

#endif
