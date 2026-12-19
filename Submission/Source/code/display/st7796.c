/**
 * @file st7796.c
 * @brief Send controller commands and stream RGB565 pixels over SPI1.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Display: Siqi Chen.
 * OpenAI Codex assisted with integration, formatting and comments.
 * Reference: Sitronix ST7796S controller data sheet.
 */

/* Delay macros use the 16 MHz instruction clock. */
#ifndef FCY
#define FCY 16000000UL
#endif
#include <xc.h>
#include <libpic30.h>
#include "st7796.h"
#include "../drivers/spi.h"

#include "../board/pinmap.h"

/* Optional foreground hook. It must leave SPI and LCD pins untouched. */
static void (*service_hook)(void);

/* Install a short service routine, or pass null to disable callbacks. */
void Siqi_ST7796_SetService(void (*service)(void))
{
    service_hook=service;
}

/* Give the foreground one opportunity to poll inputs during a draw. */
void Siqi_ST7796_Service(void)
{
    if(service_hook) service_hook();
}

/* Send one command byte with the data/command line low. */
static void send_cmd(uint8_t v)
{
    LCD_DC=0; LCD_CS=0;
    (void)Siqi_SPI_Transfer(v);
    LCD_CS=1;
}

/* Send one parameter byte with the data/command line high. */
static void send_data(uint8_t v)
{
    LCD_DC=1; LCD_CS=0;
    (void)Siqi_SPI_Transfer(v);
    LCD_CS=1;
}

/* Set inclusive pixel bounds, then start a memory write at the top left. */
static void set_window(uint16_t x0,uint16_t y0,uint16_t x1,uint16_t y1)
{
    send_cmd(0x2A);
    send_data((uint8_t)(x0>>8)); send_data((uint8_t)x0);
    send_data((uint8_t)(x1>>8)); send_data((uint8_t)x1);
    send_cmd(0x2B);
    send_data((uint8_t)(y0>>8)); send_data((uint8_t)y0);
    send_data((uint8_t)(y1>>8)); send_data((uint8_t)y1);
    send_cmd(0x2C);
}

/* Send the high byte of a packed RGB565 color first. */
static void send_color(uint16_t color)
{
    (void)Siqi_SPI_Transfer((uint8_t)(color>>8));
    (void)Siqi_SPI_Transfer((uint8_t)color);
}

/* Reset the display and select portrait addressing and 16-bit color. */
void Siqi_ST7796_Init(void)
{
    LCD_RST=0; __delay_ms(50);
    LCD_RST=1; __delay_ms(100);
    /* Unlock the extended registers before changing scan and power settings. */
    send_cmd(0xF0);send_data(0xC3);
    send_cmd(0xF0);send_data(0x96);
    send_cmd(0x36);send_data(0x48);
    send_cmd(0x3A);send_data(0x55);
    send_cmd(0xB4);send_data(0x01);
    send_cmd(0xC0);send_data(0x80);send_data(0x64);
    send_cmd(0xC1);send_data(0x13);
    send_cmd(0xC2);send_data(0xA7);
    send_cmd(0xC5);send_data(0x09);
    /* Lock the extended registers before leaving sleep mode. */
    send_cmd(0xF0);send_data(0x3C);
    send_cmd(0xF0);send_data(0x69);
    send_cmd(0x11);__delay_ms(120);
    send_cmd(0x29);__delay_ms(50);
}

/* Fill a rectangle at (x,y). Clip width and height to the panel edges. */
void Siqi_ST7796_FillRect(uint16_t x,uint16_t y,uint16_t w,
                          uint16_t h,uint16_t color)
{
    uint32_t n;  /* Pixels left in the clipped rectangle. */
    if (!w || !h || x>=SIQI_LCD_WIDTH || y>=SIQI_LCD_HEIGHT) return;
    if (w>(uint16_t)(SIQI_LCD_WIDTH-x)) w=(uint16_t)(SIQI_LCD_WIDTH-x);
    if (h>(uint16_t)(SIQI_LCD_HEIGHT-y)) h=(uint16_t)(SIQI_LCD_HEIGHT-y);
    set_window(x,y,(uint16_t)(x+w-1u),(uint16_t)(y+h-1u));
    LCD_DC=1; LCD_CS=0;
    n=(uint32_t)w*h;
    /* Poll between pixel groups without reopening the LCD window. */
    while(n) {
        /* Number of pixels to send before the next callback. */
        uint16_t count=n>192u ? 192u : (uint16_t)n;
        n-=count;
        while(count-- && !Siqi_SPI_HasError()) send_color(color);
        if (Siqi_SPI_HasError()) { LCD_CS=1; return; }
        Siqi_ST7796_Service();
    }
    LCD_CS=1;
}

/* Fill the entire 320 by 480 display with one RGB565 color. */
void Siqi_ST7796_FillScreen(uint16_t color)
{
    Siqi_ST7796_FillRect(0,0,SIQI_LCD_WIDTH,SIQI_LCD_HEIGHT,color);
}

/* Scale a 16 by 16 sprite at (x,y). Skip null or partially visible images. */
void Siqi_ST7796_DrawSprite16(uint16_t x,uint16_t y,
                              const uint16_t sprite[16][16],uint8_t scale)
{
    uint8_t r,c,rr,cc;  /* Row, column and their repeat indices. */
    uint16_t size;  /* Scaled side length in pixels. */
    if (sprite==0 || scale==0u || scale>10u) return;
    size=(uint16_t)(16u*scale);
    if (x>=SIQI_LCD_WIDTH || y>=SIQI_LCD_HEIGHT ||
        size>(SIQI_LCD_WIDTH-x) || size>(SIQI_LCD_HEIGHT-y)) return;
    set_window(x,y,(uint16_t)(x+size-1u),(uint16_t)(y+size-1u));
    LCD_DC=1;LCD_CS=0;
    /* Repeat each pixel and output row without allocating a scaled buffer. */
    for(r=0;r<16u;++r) for(rr=0;rr<scale;++rr) {
        for(c=0;c<16u;++c) for(cc=0;cc<scale;++cc)
            send_color(sprite[r][c]);
        if (Siqi_SPI_HasError()) { LCD_CS=1; return; }
        Siqi_ST7796_Service();
    }
    LCD_CS=1;
}
