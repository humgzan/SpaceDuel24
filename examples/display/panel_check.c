/**
 * @file panel_check.c
 * @brief Draw one centered red square on white in a separate PIC24 target.
 * @note AI-assisted example. See docs/library for the source list.
 */
#include "../../code/board/board.h"
#include "../../code/drivers/spi.h"
#include "../../code/display/st7796.h"

volatile uint8_t panel_fault; /**< Nonzero on an SPI timeout. */

/** @brief Draw the reference image once and leave it visible. */
int main(void)
{
    board_clock_init();
    Siqi_PinsInit();
    Siqi_SPI_Init();
    Siqi_ST7796_Init();
    Siqi_ST7796_FillScreen(0xFFFFu);
    Siqi_ST7796_FillRect(136, 216, 48, 48, 0xF800u);
    panel_fault = Siqi_SPI_HasError();
#ifndef BASIC_HOST_TEST
    for (;;) { }
#else
    return panel_fault;
#endif
}
