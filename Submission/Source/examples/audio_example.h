/**
 * @file audio_example.h
 * @brief Set up the PIC24FJ64GA002 for a standalone audio example.
 *
 * @author Justin Xu
 * @date 2026-12-18
 *
 * Student ID: 6069582
 * EE 2361, Fall 2026, Final Project
 *
 * OpenAI Codex assisted with the example and comments.
 * Reference: Microchip PIC24FJ64GA002 data sheet, DS39881E.
 */

#ifndef AUDIO_EXAMPLE_H
#define AUDIO_EXAMPLE_H

#include "../code/audio/audio.h"

/* Instruction clock shared by the delay routines and audio timers. */
#define EXAMPLE_FCY_HZ 16000000UL


#ifndef AUDIO_HOST_TEST
#include <xc.h>

/* Each standalone project has one main file. Only that file includes this
 * header. The game supplies its own clock, configuration bits and routing. */
#pragma config FNOSC = FRCPLL, POSCMOD = NONE, IESO = OFF
#pragma config FCKSM = CSDCMD, GCP = OFF, GWRP = OFF
#pragma config FWDTEN = OFF, JTAGEN = OFF, ICS = PGx1, IOL1WAY = OFF

#define PPS_LOCK_BIT  0x40u  /* IOLOCK in the low byte of OSCCON. */
#define PPS_OC1_CODE    18u  /* OC1 function code for the RP7 output. */
#endif


/* Set the clock and route OC1 before starting the mixer.
 * Return false if routing or initialization fails. The host skips I/O. */
static bool audio_example_init(void)
{
#ifndef AUDIO_HOST_TEST
    /* The PLL supplies a 32 MHz system clock and a 16 MHz instruction clock. */
    CLKDIVbits.RCDIV = 0;
    while (!OSCCONbits.LOCK) {
        /* Wait for the clock to stabilize before starting the timers. */
    }

    /* Route OC1 to RB7 (pin 16) and lock the pin assignment again. */
    LATBbits.LATB7 = 0;
    TRISBbits.TRISB7 = 0;
    __builtin_write_OSCCONL(OSCCON & ~PPS_LOCK_BIT);
    RPOR3bits.RP7R = PPS_OC1_CODE;
    __builtin_write_OSCCONL(OSCCON | PPS_LOCK_BIT);

    if (RPOR3bits.RP7R != PPS_OC1_CODE) {
        return false;
    }
#endif

    return audio_init(EXAMPLE_FCY_HZ);
}

#endif /* AUDIO_EXAMPLE_H */
