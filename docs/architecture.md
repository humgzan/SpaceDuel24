# Software Architecture

The PIC24 runs the game and display in the foreground. Timer1 maintains a millisecond clock and Timer3 mixes audio. All paths below are relative to the repository root.

See the [API reference](api.md) for inputs, outputs and reuse examples.

## 1. Application

| File | What goes here | Interface |
| --- | --- | --- |
| `code/app/main.c` | Program entry point, startup order, and main loop. Read input, update the game, pass events to audio, and pass the current state to the renderer. | Entry point and module calls |
| `code/app/game.c` | Match state, player and projectile movement, half-field limits, collisions, countdown, and win or draw rules. Keep rule constants here. | Implements game initialization and updates |
| `code/app/game.h` | Types for player commands, game state used by other modules, and game events. | Initialize or reset a match, update from input and time, and read state and events |
| `code/app/view.c` and `view.h` | Copy the live state into a renderer frame, forward clash effects and track result visibility. | `view_begin()` and `view_tick()` |

### Round lifecycle

1. Start the board clock, display and renderer. Map OC1 and initialize audio. If audio setup fails, the game can still run.
2. Poll both joysticks every 5 ms. Once both are ready, clear pending shots, start the round clock and play the battle track.
3. Run at most one game step per 20 ms interval. A shot costs 25 energy and needs a free slot. Each step restores one energy point. Opposing shots cancel on contact. The countdown uses elapsed time, so a slow frame does not extend a round.
4. Capture up to eight shots per player before drawing. During long transfers the LCD service callback may poll input and advance the match. Only the outer loop starts a draw or a new round.
5. Wait for the result to become visible. After both switches have been released, a rematch starts when both are down and the result has been visible for at least one second. Reset the input latches before play resumes.

A failed ADC read clears movement and pending fire. The game clock and existing shots continue while the input adapter recalibrates.

## 2. Input and output

| File | What goes here | Interface |
| --- | --- | --- |
| `code/joystick/joystick.c` | Startup center calibration, dead zone, piecewise linear scaling, and button debounce. Keep separate state for each player. | Converts raw ADC values and button samples into player input |
| `code/joystick/joystick.h` | Raw sample and processed input types. | Initialize or calibrate a controller, update from a sample, and return X/Y direction and a fire event |
| `code/display/renderer.c` | Map game coordinates to screen pixels. Draw the field, ships, bullets, timer, bars, and result screen. Track areas that need to be redrawn. | Implements drawing from the current game state |
| `code/display/renderer.h` | Renderer entry points and any data needed by its caller. | Initialize the view and render a game update |
| `code/display/st7796.c` and `st7796.h` | Send LCD commands and pixel data through SPI1. | Register the foreground service callback with `Siqi_ST7796_SetService()` |
| `code/display/graphics_assets.h` | Display assets such as sprite bitmaps, character shapes, and color definitions. | Asset data for display code |
| `code/audio/audio.c` | Note sequences, sound selection, playback timing, and OC/PWM control while audio is its only user. | Implements background music and sound effects |
| `code/audio/audio.h` | Audio event types and public functions. | Initialize audio and request sounds from the foreground |

## 3. PIC24 drivers

| File | What goes here | Interface |
| --- | --- | --- |
| `code/drivers/adc.c` and `adc.h` | ADC peripheral setup, channel selection, and sample reads. | Initialize the ADC and return raw readings for a requested channel |
| `code/drivers/spi.c` and `spi.h` | SPI peripheral setup and transfers. | Initialize the bus and send bytes or a block of data |

### Driver Layer Design Rules & Contracts

1. **Strict Hardware Abstraction (Zero Game Logic)**:
   - Drivers must remain 100% reusable and decoupled from game mechanics.
   - `adc.c` samples analog channels and returns raw 10-bit integer readings (`0` to `1023`). Do not place joystick deadzone filters, sensitivity scaling, or center calibration logic here (handled exclusively by `code/joystick/joystick.c`).
   - `spi.c` strictly manages the SPI bus state, clock timing, and byte/buffer transmissions. Keep ST7796 commands in the LCD driver and drawing logic in the renderer.

2. **Downstream-Only Dependency**:
   - Driver implementations (`.c`) may only `#include` their matching public header (`adc.h`, `spi.h`), `"board/pinmap.h"`, toolchain headers (`<xc.h>`), and standard C library headers (`<stdint.h>`, `<stdbool.h>`).
   - Drivers must **never** `#include` subsystem headers (`joystick.h`, `renderer.h`, `audio.h`) or application headers (`game.h`).

3. **Subsystem Ownership**:
   - **`code/drivers/adc.*`**: The board adapter reads four analog axes and passes samples to the joystick module.
   - **`code/drivers/spi.*`**: The ST7796 driver owns SPI1 transfers. A timeout latches an error until SPI is initialized again.
   - *Note on Audio*: Audio tone generation utilizes the PIC24 Output Compare peripheral (OC1 via Timer2 PWM per `docs/resources.md`) and is encapsulated directly within `code/audio/audio.c` without requiring a standalone driver file.

## 4. Board setup

| File | What goes here | Interface |
| --- | --- | --- |
| `code/board/pinmap.h` | Named pins, ADC channels, and peripheral assignments for this board. | Shared pin and channel definitions |
| `code/board/board.c` and `board.h` | Startup clock, GPIO directions, analog and digital pin modes, PPS setup, and the shared time base. | Board initialization and a way to read elapsed time |
| `code/board/config_bits.c` | PIC24 configuration pragmas, defined in one place. | Build-time chip settings |

Keep the shared pin, timer, and interrupt assignments in [Hardware Resources](resources.md).

## Application flow

```mermaid
flowchart TD
    A[Initialize board and libraries] --> B[Wait for both sticks to calibrate]
    B --> C[Reset commands and match clock]
    C --> D[Poll input and advance game]
    D --> E[Dispatch audio from event counters]
    E --> F[Snapshot both players and draw]
    F --> G{Round over?}
    G -->|No| D
    G -->|Yes| H[Finish effects and display result]
    H --> I{Both released once, both held now and delay elapsed?}
    I -->|No| H
    I -->|Yes| C
```

The LCD calls service_game between transfer chunks. It can advance the game, but must never start a second draw. The view freezes the HUD, all shot slots and new impact centers first. Otherwise one frame could mix two game steps. The game stores the latest eight impact positions in a ring. Only the renderer times the animations. Four spark slots and two ship explosions share the effect array.

## Interface agreements

| Connection | Contract |
| --- | --- |
| Joystick → game | Axis values range from −100 to 100. Each debounced press yields one request. A rejected shot consumes the request. |
| Game → renderer | Pixel coordinates use the top-left origin. Player index 0 is the lower ship. Each 25 HP increment maps to one heart. |
| Game → audio | Compare shot, hit and clash counters after each update. A terminal cue takes precedence. See [audio events](audio/integration.md#game-events). |
| Board → game | Subtract unsigned 16-bit timestamps to handle clock rollover. Timer3 advances audio independently. |

Put public declarations in the module header and keep internal helpers in the source file. Write the agreed ranges, units, and event behavior next to the declarations so callers can use them directly.

## Development guides

See the [SpaceDuel24 Wiki](https://github.com/humgzan/SpaceDuel24/wiki) for setup, team workflow, and MPLAB X instructions. Keep module responsibilities and interface agreements in this document.

## Board ownership

The production board directory contains four files. pinmap.h assigns input channels, display GPIO, audio routing and PPS values. board.c configures the clock, Timer1, controller adapter, TFT pins and OC1 routing. board.h exposes the public calls. config_bits.c owns the oscillator and PPS configuration. Each PPS initialization preserves the other peripheral mappings. The two independent PPS writes rely on IOL1WAY being off.

Keep the original Siqi function names for existing callers. Include board.h for Siqi_PinsInit, drivers/spi.h for byte transfers and display/st7796.h for panel operations. The renderer owns pixels. The view owns conversion of a match to one immutable frame. Neither determines the collision outcome.
