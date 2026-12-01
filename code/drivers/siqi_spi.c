#include <xc.h>
#include "siqi_spi.h"

void Siqi_SPI_Init(void)
{
    SPI1STATbits.SPIEN = 0;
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
    SPI1BUF = data;
    while (!SPI1STATbits.SPIRBF) { }
    return (uint8_t)SPI1BUF;
}

void Siqi_SPI_WriteBuffer(const uint8_t *data, uint16_t length)
{
    uint16_t i;
    if (data == 0) return;
    for (i = 0; i < length; ++i) (void)Siqi_SPI_Transfer(data[i]);
}
