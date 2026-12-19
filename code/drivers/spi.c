/**
 * @file spi.c
 * @brief SPI1 master with a latched timeout. Implementation.
 * @details See docs/architecture.md and docs/resources.md for integration boundaries.
 * @note AI-assisted documentation and refactoring. See docs/contributions.md.
 */
#include <xc.h>
#include "spi.h"

/* Poll budget per byte, independent of Timer1. Foreground use only. */
#define SPI_POLL_LIMIT 4096u
static uint8_t failed;

uint8_t Siqi_SPI_HasError(void) { return failed; }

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

uint8_t Siqi_SPI_Transfer(uint8_t data)
{
    uint16_t remaining = SPI_POLL_LIMIT;
    if (failed) return 0;
    SPI1BUF = data;
    while (!SPI1STATbits.SPIRBF) {
        if (--remaining == 0u) {
            failed = 1;
            SPI1STATbits.SPIEN = 0;
            return 0;
        }
    }
    return (uint8_t)SPI1BUF;
}

void Siqi_SPI_WriteBuffer(const uint8_t *data, uint16_t length)
{
    uint16_t i;
    if (data == 0) return;
    for (i = 0; i < length && !failed; ++i) (void)Siqi_SPI_Transfer(data[i]);
}
