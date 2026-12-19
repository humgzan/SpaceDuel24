# Space Duel 24 display library

The display library drives an ST7796S panel over SPI1. A renderer updates ships, shots, health, energy, time and effects. Applications can draw directly on the panel or submit complete game frames.

## Hardware and setup

Use the [Hosyond B0CKRJ81B5](https://www.amazon.com/dp/B0CKRJ81B5) 4-inch TFT with a [Sitronix ST7796S](https://www.lcdwiki.com/res/MSP4021/ST7796S-Sitronix.pdf) controller. This prototype powers VCC and LED/BL from 3.3 V. Connect SCK, MOSI, CS, DC and RESET to RB8 through RB12 in order. Use the [system wiring](Hardware.md) for physical pins and common ground.

Follow the [PIC24 build settings](../README.md#build-and-play). For the [panel check](../Source/examples/basic/panel_check.c), use that entry point and these six source files under `Source/code/`.

- `board/board.c`, `board/config_bits.c`, `drivers/adc.c` and `joystick/joystick.c`. The shared board file also calls the input drivers.
- [drivers/spi.c](../Source/code/drivers/spi.c) and [display/st7796.c](../Source/code/display/st7796.c).

## Program flow and reuse

1. Start the board clock and call [Siqi_PinsInit](Game.md#board-api) before initializing SPI1 and the panel. Keep the clock at 16 MHz for reset delays.
2. Use portrait coordinates with the origin at the top left. X increases rightward from 0 to 319 and Y downward from 0 to 479. A pixel uses RGB565.
3. Initialize the renderer and submit a stable frame. [graphics_assets.h](../Source/code/display/graphics_assets.h) defines the palette, ships and result lettering. The renderer merges overlapping regions and compares two 48-pixel buffers. Together they use 192 bytes. Only changed runs of one color reach the panel.
4. Keep all drawing in the foreground. During long transfers the optional service callback can poll controls. It must never draw, access SPI1 or change LCD pins.
5. After a timeout, stop drawing and reinitialize SPI1, the panel and the renderer before submitting a fresh frame. The current game does not recover automatically.

## Public API

### [SPI1](../Source/code/drivers/spi.h)

| C signature | Arguments | Result and side effects |
| --- | --- | --- |
| `void Siqi_SPI_Init(void);` | None | Start an 8-bit master with CKP = 0 and CKE = 1. Clear the fault latch. |
| `uint8_t Siqi_SPI_HasError(void);` | None | Return 1 after a timeout until reinitialization, otherwise 0. |
| `uint8_t Siqi_SPI_Transfer(uint8_t data);` | One transmit byte | Return the received byte. After 4,096 unsuccessful polls disable SPI1, latch the fault and return 0. Check the latch because 0 is also valid data. |
| `void Siqi_SPI_WriteBuffer(const uint8_t *data, uint16_t length);` | Readable buffer and byte count | Send in order until the first fault. Null data or zero length sends nothing. |

### [Panel](../Source/code/display/st7796.h)

| C signature | Arguments | Result and side effects |
| --- | --- | --- |
| `void Siqi_ST7796_Init(void);` | None. Set up pins and SPI1 first. | Reset the panel and select RGB565. |
| `void Siqi_ST7796_SetService(void (*service)(void));` | Short foreground callback, or NULL to disable | Register the callback. The panel may remain selected during a call. |
| `void Siqi_ST7796_Service(void);` | None | Call the registered routine once if present. |
| `void Siqi_ST7796_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565);` | Top-left x/y, width and height in pixels, RGB565 color | Clip right and bottom. Skip empty rectangles and off-screen origins. Service the callback after at most 192 pixels. |
| `void Siqi_ST7796_FillScreen(uint16_t rgb565);` | RGB565 color | Fill the whole panel using the rectangle routine. |
| `void Siqi_ST7796_DrawSprite16(uint16_t x, uint16_t y, const uint16_t sprite[16][16], uint8_t scale);` | Top-left x/y, a 16 × 16 RGB565 array and scale 1–10 | Draw an opaque square of side 16 × scale pixels. Skip null, invalid or partly visible sprites. Service each output row. |

### [Renderer](../Source/code/display/renderer.h)

Direct calls use player IDs 1 and 2. Frame indices are 0 and 1. Ship origins must fit X 14–254 and Y 240–412 for P1 or 20–192 for P2. Shot origins must fit X 14–294 and Y 20–452. These bounds include both endpoints.

| C signature | Arguments | Result and side effects |
| --- | --- | --- |
| `void Renderer_Init(void);` | None. Initialize the panel first. | Reset the scene and results. Show full health, full energy and 30 seconds. |
| `void Renderer_UpdateBackground(uint32_t round_ms);` | Elapsed round time in ms | Scroll enabled clouds until a result is requested. |
| `void Renderer_SetHP(uint8_t player, uint8_t percent);` | Player ID and health percent | Cap at 100. Round up to one heart per 25 HP or update the health bar. |
| `void Renderer_SetHearts(uint8_t player, uint8_t remaining);` | Player ID and remaining hearts | Cap at four and update health. |
| `void Renderer_SetEnergy(uint8_t player, uint8_t energy);` | Player ID and energy percent | Cap at 100 and update the energy bar. |
| `void Renderer_SetTimer(uint8_t seconds);` | Whole seconds remaining | Show up to 99 seconds facing both seats. |
| `void Renderer_DrawFrame(const RendererFrame *frame);` | Stable frame with both players, all eight shot slots each and remaining time | Update HUD and changed pixels. Hide invalid objects and ships with zero hearts. Ignore null frames and frames after a result request. |

### Ships and projectiles

| C signature | Arguments | Result and side effects |
| --- | --- | --- |
| `void Renderer_DrawShip(uint8_t player, uint16_t x, uint16_t y);` | Player ID and ship origin in pixels | Display a valid ship during play. |
| `void Renderer_ClearShip(uint16_t x, uint16_t y);` | Displayed ship origin in pixels | Hide the matching ship and restore the background. |
| `void Renderer_MoveShip(uint8_t player, uint16_t old_x, uint16_t old_y, uint16_t new_x, uint16_t new_y);` | Player ID, old origin and new origin in pixels | Move to the new position. Use the displayed position if the old coordinates are stale. |
| `void Renderer_DrawBullet(uint8_t player, uint16_t x, uint16_t y);` | Player ID and shot origin in pixels | Add a shot. Ignore duplicate positions for the same player or a full pool. |
| `void Renderer_ClearBullet(uint16_t x, uint16_t y);` | Shot origin in pixels | Remove matching shots from both pools. |

### Effects and results

Use one continuous millisecond clock for all effects. Keep calling `Renderer_UpdateEffects` after the last hit.

| C signature | Arguments | Result and side effects |
| --- | --- | --- |
| `void Renderer_SpawnSpark(int16_t cx, int16_t cy, uint32_t now_ms);` | Center X 14–301, Y 20–459 and current tick in ms | Start a 160 ms spark. Reuse slot zero if all four spark slots are busy. |
| `void Renderer_DestroyShip(uint8_t player, uint16_t x, uint16_t y, uint32_t now_ms);` | Player ID, last ship origin and current tick in ms | Clear health, remove the ship and start a 360 ms explosion. Keep its hearts at zero in later frames. |
| `void Renderer_UpdateEffects(uint32_t now_ms);` | Current tick in ms | Advance active effects and show a waiting result once they finish. |
| `void Renderer_ShowResult(RendererResult result);` | RENDERER_DRAW, RENDERER_P1_WIN or RENDERER_P2_WIN | Request a result after the last frame. Delay the banner until effects end. |
| `uint8_t Renderer_ResultVisible(void);` | None | Return 1 in result mode, otherwise 0. This reports software state only. |
| `void Renderer_UpdateResult(uint32_t elapsed_ms);` | Milliseconds since the result request | Animate the visible result in four 180 ms phases. |

## Basic usage

Run the [panel check](../Source/examples/basic/panel_check.c). After clock, pin, SPI and panel setup, the two calls below should produce a centered red square on white.

```c
Siqi_ST7796_FillScreen(0xFFFFu);
Siqi_ST7796_FillRect(136, 216, 48, 48, 0xF800u);
```

Expect `panel_fault == 0`. A disconnected panel can still pass the SPI timeout check. Inspect the image as well.

## Advanced usage

Replace the panel entry point with [diagnostics.c](../Source/examples/advanced/diagnostics.c). Keep the same six dependencies and add [renderer.c](../Source/code/display/renderer.c). Connect both sticks, center them and watch `diagnostic_stage`.

| Stage | Expected observation |
| --- | --- |
| 1 | CS stays high during SPI probe bytes A5, 55 and AA. |
| 2 | A black tile scales to 48 × 48 pixels. P2 uses fixed calibration and P1 measures a new center. |
| 3 | A shot disappears, the lower ship moves 48 pixels right and the background is restored. |
| 4 | The SPI fault latch is clear. Verify the images separately. |

For the full renderer, [view.c](../Source/code/app/view.c) submits both players and all shot slots, advances clouds, displays impacts and requests the final result. The [game loop](../Source/code/app/main.c) installs the service callback and controls rematches. Define `RENDERER_ENABLE_CLOUDS`, `RENDERER_WHITE_BACKGROUND` and `RENDERER_HP_BAR` consistently across files. White overrides clouds. The default is a scrolling sky with hearts.
