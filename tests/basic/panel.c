/** @file panel.c
 * @brief AI-assisted test of the ST7796 address windows and every color byte.
 */
#include <assert.h>
#include <stdint.h>
#include "../../code/drivers/spi.h"
#define main panel_main
#include "../../examples/display/panel_check.c"
#undef main

int _LATB10, _LATB11, _LATB12;
static unsigned pixel_bytes, window, command, index_in_axis, fault;
static const unsigned bounds[2][4] = {{0,319,0,479}, {136,183,216,263}};

void board_clock_init(void) {}
void Siqi_PinsInit(void) {}
void Siqi_SPI_Init(void) {}
uint8_t Siqi_SPI_HasError(void) { return fault && (window > 1 || pixel_bytes >= 6); }

/** @brief Check command, address and RGB565 byte order while CS is low. */
uint8_t Siqi_SPI_Transfer(uint8_t b)
{
    assert(!_LATB10);
    if (!_LATB11) {
        if (command == 0x2A || command == 0x2B)
            assert(index_in_axis == 4);
        if (b == 0x2B) assert(command == 0x2A);
        if (b == 0x2C) {
            assert(command == 0x2B);
            if (window) assert(pixel_bytes == (fault ? 6u : 320u * 480u * 2u));
            ++window;
            pixel_bytes = 0;
        }
        command = b;
        index_in_axis = 0;
    } else if (command == 0x2A || command == 0x2B) {
        assert(window < 2 && index_in_axis < 4);
        unsigned axis = command == 0x2A ? 0 : 2;
        unsigned value = bounds[window][axis + index_in_axis / 2];
        assert(b == (uint8_t)(value >> (index_in_axis % 2 ? 0 : 8)));
        ++index_in_axis;
    } else if (command == 0x2C) {
        assert(b == (window == 1 ? 255 : (pixel_bytes % 2 ? 0 : 248)));
        ++pixel_bytes;
    }
    return 0;
}

int main(void)
{
    assert(panel_main() == 0 && window == 2 && pixel_bytes == 48u * 48u * 2u);
    assert(!panel_fault && _LATB10);
    fault = 1;
    command = window = pixel_bytes = 0;
    assert(panel_main() != 0 && panel_fault && _LATB10);
    return 0;
}
