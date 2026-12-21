/**
 * @file panel_check.c
 * @brief Draw one centered red square on a white display.
 *
 * @author Jason Zhang (panel example)
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Display driver: Siqi Chen.
 * OpenAI Codex assisted with this example and its documentation.
 * Reference: Sitronix ST7796S controller data sheet.
 */

#include "../../code/board/board.h"
#include "../../code/drivers/spi.h"
#include "../../code/display/st7796.h"

volatile uint8_t panel_fault; /**< Nonzero on an SPI timeout. */

/* Draw once. The board holds the image. A host build returns the SPI fault
 * flag. */
int main(void)
{
    /* Set the clock before the reset delays and initialize pins before SPI1. */
    board_clock_init();
    Siqi_PinsInit();
    Siqi_SPI_Init();
    Siqi_ST7796_Init();
    Siqi_ST7796_FillScreen(0xFFFFu);
    /* Center a 48 px square on the 320 by 480 panel. */
    Siqi_ST7796_FillRect(136, 216, 48, 48, 0xF800u);
    panel_fault = Siqi_SPI_HasError();
#ifndef BASIC_HOST_TEST
    for (;;) { }
#else
    return panel_fault;
#endif
}
