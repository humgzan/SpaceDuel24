/* STANDALONE DISPLAY TEST ONLY. Exclude from the team's production firmware.
 * Use previously verified oscillator/config bits (FCY is assumed 16 MHz).
 */
#ifndef FCY
#define FCY 16000000UL
#endif
#include <xc.h>
#include "siqi_pins.h"
#include "siqi_spi.h"
#include "siqi_st7796.h"
#include "renderer.h"

int main(void)
{
    Siqi_PinsInit();
    Siqi_SPI_Init();
    Siqi_ST7796_Init();
    Renderer_Init();
    Renderer_DrawShip(2u,136u,94u);
    Renderer_DrawShip(1u,136u,338u);
    Renderer_DrawBullet(2u,156u,175u);
    Renderer_DrawBullet(1u,156u,290u);
    Renderer_SetHearts(1u,2u);
    Renderer_SetHearts(2u,1u);
    Renderer_SetEnergy(1u,75u);
    Renderer_SetEnergy(2u,50u);
    Renderer_SetTimer(25u);
    /* Zero-size and clipped rectangle tests */
    Siqi_ST7796_FillRect(100u,100u,0u,10u,0u);
    Siqi_ST7796_FillRect(319u,479u,2u,2u,0u);
    while(1) { }
    return 0;
}
