/**
 * @file config_bits.c
 * @brief Select the clock, programming pair and PPS lock policy.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Shared board setup: Space Duel 24 team.
 * OpenAI Codex assisted with integration, formatting and comments.
 * Reference: Microchip PIC24FJ64GA002 data sheet, DS39881E.
 */

#include <xc.h>

/* Run from the internal oscillator and PLL without an external crystal. */
#pragma config FNOSC = FRCPLL, POSCMOD = NONE, IESO = OFF
#pragma config FCKSM = CSDCMD, GCP = OFF, GWRP = OFF

/* Use PGx1 for Snap. Keep the watchdog and JTAG disabled for this build. */
#pragma config FWDTEN = OFF, JTAGEN = OFF, ICS = PGx1
/* Audio and the existing display driver each lock PPS after their own pins. */
#pragma config IOL1WAY = OFF
