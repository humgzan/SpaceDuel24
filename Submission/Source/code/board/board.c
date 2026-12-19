/**
 * @file board.c
 * @brief Share Timer1, controller sampling and peripheral pin routing.
 *
 * @author Puze Han (inputs), Siqi Chen (display)
 * @author Justin Xu (audio), Jason Zhang (board integration)
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * OpenAI Codex assisted with integration, formatting and comments.
 * Reference: Microchip PIC24FJ64GA002 data sheet, DS39881E.
 */

/* OpenAI Codex helped implement Puze Han's input adapter. Siqi Chen's TFT
 * mapping and Justin Xu's OC1 route use separate PPS outputs. */
#include "board.h"
#include "pinmap.h"
#include "../drivers/adc.h"
#include <stddef.h>

/* Return true only while all six input pins remain available. */
static bool input_pins_ready(void)
{
    return !OSCCONbits.SOSCEN && (AD1PCFG & INPUT_ANALOG_MASK) == 0u &&
           INPUT_P1_X_TRIS && INPUT_P1_Y_TRIS && INPUT_P2_X_TRIS &&
           INPUT_P2_Y_TRIS && INPUT_P1_FIRE_TRIS && INPUT_P2_FIRE_TRIS;
}

/* Fill raw with two controller samples. Discard partial data on failure. */
static bool read_inputs(JoystickRawInput raw[JOYSTICK_PLAYER_COUNT])
{
    /* Read all four axes before publishing either switch level. */
    if (!adc_read(INPUT_P1_X_CHANNEL, &raw[0].x) ||
        !adc_read(INPUT_P1_Y_CHANNEL, &raw[0].y) ||
        !adc_read(INPUT_P2_X_CHANNEL, &raw[1].x) ||
        !adc_read(INPUT_P2_Y_CHANNEL, &raw[1].y)) {
        return false;
    }
    raw[0].fireLevel = INPUT_P1_FIRE_LEVEL;
    raw[1].fireLevel = INPUT_P2_FIRE_LEVEL;
    return true;
}

/* Configure ADC1 and both controllers at nowMs. Return false on a pin
 * conflict, invalid configuration or failed conversion. */
bool board_inputs_init(JoystickState *state, const JoystickConfig *config,
                       uint32_t instructionHz, uint16_t nowMs)
{
    /* Initial axis counts and SW levels. */
    JoystickRawInput raw[JOYSTICK_PLAYER_COUNT];
    if (state == NULL || config == NULL || OSCCONbits.SOSCEN ||
        !adc_init(instructionHz)) {
        return false;
    }
    /* Reserve only the six input pins. Preserve the display reset setting. */
    INPUT_P1_X_TRIS = 1;
    INPUT_P1_Y_TRIS = 1;
    INPUT_P2_X_TRIS = 1;
    INPUT_P2_Y_TRIS = 1;
    INPUT_P1_FIRE_TRIS = 1;
    INPUT_P2_FIRE_TRIS = 1;
    AD1PCFG &= (uint16_t)~INPUT_ANALOG_MASK;
    if (!read_inputs(raw)) {
        return false;
    }
    return joystick_init(state, config, raw, nowMs);
}

/* Return false on a pin conflict or bad sample. Skip duplicate ticks. */
bool board_inputs_poll(JoystickState *state, uint16_t nowMs)
{
    /* Samples for one shared tick. */
    JoystickRawInput raw[JOYSTICK_PLAYER_COUNT];
    if (state == NULL || !state->initialized || !input_pins_ready()) {
        return false;
    }
    if (nowMs == state->lastUpdateMs) {
        return true;
    }
    if (!read_inputs(raw)) {
        return false;
    }
    return joystick_update(state, raw, nowMs);
}

/* Wrapping millisecond count shared with the foreground. */
static volatile uint16_t milliseconds;

/* Advance the 16-bit tick only. Keep ADC and display work in the foreground. */
void __attribute__((interrupt, no_auto_psv)) _T1Interrupt(void)
{
    _T1IF = 0;
    milliseconds++;
}

/* Start the 1 ms time base once the PLL locks. */
void board_clock_init(void)
{
    CLKDIVbits.RCDIV = 0;
    /* The application configuration selects FRCPLL. Start the shared 1 ms
     * clock after lock, using 1:1 prescaling and PR1 = 15999 at 16 MHz. */
    while (!OSCCONbits.LOCK) { }
    T1CON = 0;
    TMR1 = 0;
    milliseconds = 0;
    PR1 = BOARD_FCY_HZ / 1000UL - 1;
    _T1IP = 4;
    _T1IF = 0;
    _T1IE = 1;
    T1CONbits.TON = 1;
}

/* Return elapsed milliseconds modulo 65536. */
uint16_t board_millis(void)
{
    return milliseconds;
}

/* Route OC1 to RP7 and return true if the mapping reads back correctly. */
bool board_audio_pin_init(void)
{
    AUDIO_LAT = 0;
    AUDIO_TRIS = 0;
    /* Clear IOLOCK for this assignment only, then lock PPS again. */
    __builtin_write_OSCCONL(OSCCON & (unsigned int)~0x40u);
    AUDIO_PPS = BOARD_PPS_OC1;  /* OC1 on pin 16. SPI1 uses RP8 and RP9. */
    __builtin_write_OSCCONL(OSCCON | 0x40u);
    return AUDIO_PPS == BOARD_PPS_OC1;
}

/* Configure the TFT control pins and route SPI1 without disturbing OC1. */
void Siqi_PinsInit(void)
{
    /* RB12 shares AN12. Preserve joystick AN0/AN1/AN4/AN5 settings. */
    LCD_RESET_DIGITAL = 1;

    LCD_CS = 1;  /* ST7796S chip select inactive */
    LCD_DC = 1;  /* Data mode */
    LCD_RST = 1;  /* Reset deasserted */
    LCD_SCK_TRIS = 0;  /* RP8 -> SPI clock */
    LCD_MOSI_TRIS = 0;  /* RP9 -> SPI MOSI */
    LCD_CS_TRIS = 0; LCD_DC_TRIS = 0; LCD_RST_TRIS = 0;

    /* Preserve RP7 when assigning the display outputs. */
    __builtin_write_OSCCONL(OSCCON & (unsigned int)~0x40u);
    LCD_SCK_PPS = BOARD_PPS_SCK1OUT; /* SCK1OUT, original tested mapping */
    LCD_MOSI_PPS = BOARD_PPS_SDO1; /* SDO1, original tested mapping */
    __builtin_write_OSCCONL(OSCCON | 0x40u);
}
