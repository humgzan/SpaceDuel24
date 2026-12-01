#include <xc.h>
#include "siqi_pins.h"

void Siqi_PinsInit(void)
{
    /* RB12 shares AN12; preserve joystick AN0/AN1/AN4/AN5 settings. */
    AD1PCFGbits.PCFG12 = 1;

    _LATB10 = 1;  /* ST7796S chip select inactive */
    _LATB11 = 1;  /* Data mode */
    _LATB12 = 1;  /* Reset deasserted */
    _TRISB8 = 0;  /* RP8 -> SPI clock */
    _TRISB9 = 0;  /* RP9 -> SPI MOSI */
    _TRISB10 = 0; _TRISB11 = 0; _TRISB12 = 0;

    /* Do not reset all PPS outputs; audio may use RP5 independently. */
    __builtin_write_OSCCONL(OSCCON & (unsigned int)~0x40u);
    RPOR4bits.RP8R = 8; /* SCK1OUT, original tested mapping */
    RPOR4bits.RP9R = 7; /* SDO1, original tested mapping */
    __builtin_write_OSCCONL(OSCCON | 0x40u);
}
