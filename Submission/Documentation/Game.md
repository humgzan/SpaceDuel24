# Space Duel 24 game, view and board library

The game tracks two ships, sixteen projectile slots and a 30 s countdown. The view captures a stable frame so the display can process input while drawing. [Build the full application](../README.md#build-and-play) or reuse the match rules alone.

## Setup and reuse

[game.h](../Source/code/app/game.h) · [game.c](../Source/code/app/game.c) · [view.h](../Source/code/app/view.h) · [view.c](../Source/code/app/view.c)

- **Rules** — Compile `game.c` with a C99 caller. Supply one `Game`, two writable `Input` values and a wrapping millisecond tick. The rules have no hardware dependencies.
- **View** — Use the [TFT and PIC24 wiring](Hardware.md) and the [display library](Display.md). Initialize the panel and renderer first. The view owns one display session.
- **Coordinates** — Index 0 controls the lower ship and index 1 the upper ship. Positive X moves right and positive Y moves down. Motion ranges from −100 to +100 percent on each axis.

## Program flow

The [system architecture diagram](Appendices/System-Architecture.pdf) traces a shot from the joystick switch to the display and speakers.

The board starts Timer1 and the TFT, then attempts audio setup before polling both controllers. The game uses a 16-bit millisecond clock. Unsigned tick differences preserve elapsed time across one wrap. The display callback can advance the game during long transfers. Only the outer loop starts a round or draws a frame.

1. Start both ships at 100 HP and 100 energy. Clamp movement to four pixels per axis per step and keep each ship in its own half.
2. Accept one pending shot if a slot is free and at least 25 energy remains. Spend 25 on success and restore one per step, up to 100. Consume rejected requests too.
3. Test collisions at spawn and after each pixel of the six-pixel shot movement. Cancel opposing shots before checking ship hits. Each hit costs 25 HP.
4. Check both ships before declaring a winner. A simultaneous knockout or a timeout gives `PEACE`. A late call advances movement once while the countdown includes the entire delay.

## Game and view API

| C signature | Arguments | Result and side effects |
| --- | --- | --- |
| `void game_init(Game *g, uint16_t now);` | Writable g and start tick now in ms | Clear the previous round and initialize both ships, counters and shot pools. |
| `void game_update(Game *g, uint16_t now, Input in[2]);` | Live g, tick now in ms and two commands in P1/P2 order | Update g in place. Clear both fire flags on a step. Timeout takes priority. A finished round stays unchanged. |
| `void view_begin(void);` | None. Initialize the renderer first. | Reset view timing and clear the previous result before the next round. |
| `bool view_tick(const Game *live, uint16_t now);` | Live state and tick now in ms | Capture a frame when due and advance effects. True while the result is visible. |

## Board API

[board.h](../Source/code/board/board.h) · [board.c](../Source/code/board/board.c) · [pinmap.h](../Source/code/board/pinmap.h) · [config_bits.c](../Source/code/board/config_bits.c)

Call from the foreground. The board uses a 16 MHz instruction clock. Keep AN0, AN1, AN4 and AN5 analog. Reserve PGx1 for programming. When porting, update the pin map and clock settings together.

| C signature | Arguments | Result and side effects |
| --- | --- | --- |
| `void board_clock_init(void);` | None | Wait for PLL lock, reset the tick and start Timer1 at 1 kHz. |
| `uint16_t board_millis(void);` | None | Elapsed milliseconds modulo 65,536. |
| `bool board_audio_pin_init(void);` | None | Route OC1 to RB7/RP7. True if the mapping reads back correctly. |
| `bool board_inputs_init(JoystickState *state, const JoystickConfig *config, uint32_t instructionHz, uint16_t nowMs);` | Writable state, two-player config, clock in Hz (1–16 MHz), current tick in ms | Configure ADC1 and six input pins. True on success. Failure preserves software state but may change hardware settings. |
| `bool board_inputs_poll(JoystickState *state, uint16_t nowMs);` | Initialized state, current tick in ms | Read both sticks and update state. A duplicate tick skips conversion. False on invalid state, pin conflict or failed read. |
| `void Siqi_PinsInit(void);` | None | Route SPI1 clock and data to RP8 and RP9. Set RB10–RB12 as TFT outputs. Preserve RP7 and the four joystick channels. |

The [controller check](../Source/examples/basic/joystick_check.c) uses the clock and the input adapter. The [panel check](../Source/examples/basic/panel_check.c) uses the TFT pin setup. The [game](../Source/code/app/main.c) combines these calls and verifies the audio pin mapping before starting the mixer.

## Basic usage

This small caller uses only the [rules](../Source/code/app/game.c). Save it beside `game.h` in a separate test project.

```c
#include "game.h"

int main(void)
{
    Game match;
    Input commands[2] = {0};

    game_init(&match, 0u);
    commands[0].fire = true;
    game_update(&match, GAME_STEP_MS, commands);

    return match.accepted[0] == 1 && !commands[0].fire ? 0 : 1;
}
```

Expect exit code 0. A fresh match accepts one P1 shot and clears the request.

## Advanced usage

The [integrated application](../Source/code/app/main.c) calls `view_begin()` before `game_init()` so a full redraw costs no playing time. It calls `game_update()` from the foreground service routine and `view_tick()` only from the outer loop. Keep the latter running after a knockout to finish the destruction effect.

Move and fire with both sticks. Opposing shots should cancel with a spark. Four unblocked hits end the round. With both ships alive at 30 s, expect `PEACE`. Release both switches and hold them down again to restart. A held restart press must not fire a shot.
