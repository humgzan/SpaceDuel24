/**
 * @file board.c
 * @brief Shared clock, input adapter and peripheral pin routing. Implementation.
 * @details See docs/architecture.md and docs/resources.md for integration boundaries.
 * @note AI-assisted documentation and refactoring. See docs/contributions.md.
 */
/* Puzehan's dual-player hardware adapter, generated with OpenAI Codex.
 * TEAM INTEGRATION: reserve these inputs in pinmap.h and ADC1 for this driver.
 * Screen initialization must preserve AN0/AN1/AN4/AN5 analog input mode.
 * RB4/RA4 require external pull-ups and a disabled secondary oscillator.
 */
#include "board.h"
#include "pinmap.h"
#include "../drivers/adc.h"
#include <stddef.h>

// BOARD-02/03 guard, generated with OpenAI Codex assistance. Report shared
// initialization conflicts rather than silently overwriting another module.
static bool input_pins_ready(void)
{
    return !OSCCONbits.SOSCEN && (AD1PCFG & INPUT_ANALOG_MASK) == 0u &&
           INPUT_P1_X_TRIS && INPUT_P1_Y_TRIS && INPUT_P2_X_TRIS &&
           INPUT_P2_Y_TRIS && INPUT_P1_FIRE_TRIS && INPUT_P2_FIRE_TRIS;
}

static bool read_inputs(JoystickRawInput raw[JOYSTICK_PLAYER_COUNT])
{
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

bool board_inputs_init(JoystickState *state, const JoystickConfig *config,
                       uint32_t instructionHz, uint16_t nowMs)
{
    JoystickRawInput raw[JOYSTICK_PLAYER_COUNT];
    if (state == NULL || config == NULL || OSCCONbits.SOSCEN ||
        !adc_init(instructionHz)) {
        return false;
    }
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

bool board_inputs_poll(JoystickState *state, uint16_t nowMs)
{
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

/* Shared application tick. Keep ADC and game work in the foreground. */
static volatile uint16_t milliseconds;

void __attribute__((interrupt, no_auto_psv)) _T1Interrupt(void)
{
    _T1IF = 0;
    milliseconds++;
}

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

uint16_t board_millis(void)
{
    return milliseconds;
}

bool board_audio_pin_init(void)
{
    AUDIO_LAT = 0;
    AUDIO_TRIS = 0;
    __builtin_write_OSCCONL(OSCCON & (unsigned int)~0x40u);
    AUDIO_PPS = BOARD_PPS_OC1;  /* OC1 on pin 16. SPI1 uses RP8 and RP9. */
    __builtin_write_OSCCONL(OSCCON | 0x40u);
    return AUDIO_PPS == BOARD_PPS_OC1;
}

void Siqi_PinsInit(void)
{
    /* RB12 shares AN12; preserve joystick AN0/AN1/AN4/AN5 settings. */
    LCD_RESET_DIGITAL = 1;

    LCD_CS = 1;  /* ST7796S chip select inactive */
    LCD_DC = 1;  /* Data mode */
    LCD_RST = 1;  /* Reset deasserted */
    LCD_SCK_TRIS = 0;  /* RP8 -> SPI clock */
    LCD_MOSI_TRIS = 0;  /* RP9 -> SPI MOSI */
    LCD_CS_TRIS = 0; LCD_DC_TRIS = 0; LCD_RST_TRIS = 0;

    /* Do not reset all PPS outputs; audio may use RP7 independently. */
    __builtin_write_OSCCONL(OSCCON & (unsigned int)~0x40u);
    LCD_SCK_PPS = BOARD_PPS_SCK1OUT; /* SCK1OUT, original tested mapping */
    LCD_MOSI_PPS = BOARD_PPS_SDO1; /* SDO1, original tested mapping */
    __builtin_write_OSCCONL(OSCCON | 0x40u);
}
