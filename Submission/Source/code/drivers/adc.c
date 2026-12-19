/**
 * @file adc.c
 * @brief Acquire 10-bit joystick readings with a bounded ADC1 wait.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Controller input: Puze Han.
 * OpenAI Codex assisted with implementation and documentation.
 * Reference: Microchip PIC24FJ64GA002 data sheet, DS39881E.
 */

#include "adc.h"
#include <stddef.h>
#include <xc.h>

/* Set up one conversion per request. Reject clocks outside 1 to 16 MHz. */
bool adc_init(uint32_t instructionHz)
{
    uint32_t divider;  /* Instruction cycles per ADC clock period. */
    if (instructionHz < 1000000ul || instructionHz > 16000000ul) {
        return false;
    }
    // TAD >= 1 us; 16 TAD acquisition allows the joystick source to settle.
    divider = (instructionHz + 999999ul) / 1000000ul;
    PMD1bits.ADC1MD = 0;
    AD1CON1 = 0;
    AD1CON2 = 0;  // Supply references, single channel, no automatic scan.
    AD1CON3 = 0;
    AD1CHS = 0;
    AD1CSSL = 0;
    AD1CON3bits.ADCS = (uint16_t)(divider - 1ul);
    AD1CON3bits.SAMC = 16;
    AD1CON1bits.SSRC = 7;
    IEC0bits.AD1IE = 0;
    IFS0bits.AD1IF = 0;
    AD1CON1bits.ADON = 1;
    return true;
}

/* Read one channel into out. Leave the previous value intact on failure. */
bool adc_read(uint16_t channel, uint16_t *out)
{
    uint16_t remaining = 65535u;  /* Polls left before timeout. */
    if (out == NULL || channel > 12u ||
        (channel >= 6u && channel <= 8u) || !AD1CON1bits.ADON) {
        return false;
    }
    /* Start sampling only after selecting a valid physical channel. */
    AD1CHSbits.CH0SA = channel;
    AD1CON1bits.DONE = 0;
    AD1CON1bits.SAMP = 1;
    /* Stop acquisition on timeout so the foreground can recover. */
    while (!AD1CON1bits.DONE) {
        if (--remaining == 0u) {
            AD1CON1bits.SAMP = 0;
            return false;
        }
    }
    *out = ADC1BUF0;
    return true;
}
