/**
 * @file pinmap.h
 * @brief Board-specific GPIO, ADC channel and PPS assignments. Public interface.
 * @details See docs/architecture.md and docs/resources.md for integration boundaries.
 * @note AI-assisted documentation and refactoring. See docs/contributions.md.
 */
#ifndef SPACE_DUEL_24_PINMAP_H
#define SPACE_DUEL_24_PINMAP_H

/* Puzehan's dual input wiring. Generated with OpenAI Codex assistance.
 * PIC24FJ64GA002, 28-pin SPDIP, top view with notch upwards.
 * Both joysticks use 3.3 V and common GND. Each independent fire button
 * connects its GPIO to GND, with its own external pull-up to 3.3 V.
 * Pins 4/5 are reserved for PGx1 programming/debugging.
 */
#include <xc.h>

#define INPUT_P1_X_PIN 2u
#define INPUT_P1_Y_PIN 3u
#define INPUT_P1_FIRE_PIN 11u
#define INPUT_P2_X_PIN 6u
#define INPUT_P2_Y_PIN 7u
#define INPUT_P2_FIRE_PIN 12u

#define INPUT_P1_X_CHANNEL 0u
#define INPUT_P1_Y_CHANNEL 1u
#define INPUT_P2_X_CHANNEL 4u
#define INPUT_P2_Y_CHANNEL 5u
#define INPUT_ANALOG_MASK 0x0033u

#define INPUT_P1_X_TRIS TRISAbits.TRISA0
#define INPUT_P1_Y_TRIS TRISAbits.TRISA1
#define INPUT_P1_FIRE_TRIS TRISBbits.TRISB4
#define INPUT_P2_X_TRIS TRISBbits.TRISB2
#define INPUT_P2_Y_TRIS TRISBbits.TRISB3
#define INPUT_P2_FIRE_TRIS TRISAbits.TRISA4
#define INPUT_P1_FIRE_LEVEL PORTBbits.RB4
#define INPUT_P2_FIRE_LEVEL PORTAbits.RA4


/** @name Audio and TFT register aliases for the 28-pin board
 *  @{
 */
#define AUDIO_LAT              LATBbits.LATB7
#define AUDIO_TRIS             TRISBbits.TRISB7
#define AUDIO_PPS              RPOR3bits.RP7R
#define LCD_SCK_PPS            RPOR4bits.RP8R
#define LCD_MOSI_PPS           RPOR4bits.RP9R
#define LCD_RESET_DIGITAL      AD1PCFGbits.PCFG12
#define LCD_CS                 _LATB10
#define LCD_DC                 _LATB11
#define LCD_RST                _LATB12
#define LCD_SCK_TRIS           _TRISB8
#define LCD_MOSI_TRIS          _TRISB9
#define LCD_CS_TRIS            _TRISB10
#define LCD_DC_TRIS            _TRISB11
#define LCD_RST_TRIS           _TRISB12
#define BOARD_PPS_OC1 18u      /**< Audio PWM on RP7. */
#define BOARD_PPS_SCK1OUT 8u   /**< SPI1 clock on RP8. */
#define BOARD_PPS_SDO1 7u      /**< SPI1 data on RP9. */
/** @} */

#endif
