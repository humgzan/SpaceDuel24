/**
 * @file spi.c
 * @brief Exchange bytes on SPI1 and latch transfer timeouts.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Display: Siqi Chen.
 * OpenAI Codex assisted with integration, formatting and comments.
 * Reference: Microchip PIC24FJ64GA002 data sheet, DS39881E.
 */

#include <xc.h>
#include "spi.h"

/* Poll budget per byte, independent of Timer1. Foreground use only. */
#define SPI_POLL_LIMIT 4096u
static uint8_t failed;  /* Sticky until SPI1 is initialized again. */

/* Return the latched fault so a caller can distinguish it from a zero byte. */
uint8_t Siqi_SPI_HasError(void) { return failed; }

/* Start an 8-bit SPI master. Clear stale receive data and the error latch. */
void Siqi_SPI_Init(void)
{
    SPI1STATbits.SPIEN = 0;
    if (SPI1STATbits.SPIRBF) (void)SPI1BUF;
    failed = 0;
    SPI1CON1 = 0;
    SPI1CON1bits.DISSCK = 0;
    SPI1CON1bits.DISSDO = 0;
    SPI1CON1bits.MODE16 = 0;
    SPI1CON1bits.SMP = 0;
    SPI1CON1bits.CKP = 0;
    SPI1CON1bits.CKE = 1;
    SPI1CON1bits.MSTEN = 1;
    SPI1CON1bits.SPRE = 7;
    SPI1CON1bits.PPRE = 3;
    SPI1STATbits.SPIROV = 0;
    SPI1STATbits.SPIEN = 1;
}

/* Send data and return the received byte, or zero after a timeout. */
uint8_t Siqi_SPI_Transfer(uint8_t data)
{
    /* Receive polls left for this byte. */
    uint16_t remaining = SPI_POLL_LIMIT;
    if (failed) return 0;
    SPI1BUF = data;
    /* Disable SPI1 on timeout. A later call must explicitly restart the bus. */
    while (!SPI1STATbits.SPIRBF) {
        if (--remaining == 0u) {
            failed = 1;
            SPI1STATbits.SPIEN = 0;
            return 0;
        }
    }
    return (uint8_t)SPI1BUF;
}

/* Write length bytes from data. Stop at the first fault or ignore null. */
void Siqi_SPI_WriteBuffer(const uint8_t *data, uint16_t length)
{
    uint16_t i;  /* Index of the next byte to send. */
    if (data == 0) return;
    for (i = 0; i < length && !failed; ++i) (void)Siqi_SPI_Transfer(data[i]);
}
