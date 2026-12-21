# Software library reference

Space Duel 24 combines a four-voice synthesizer, two calibrated controls and an ST7796 display on a PIC24FJ64GA002. Each module can also serve a smaller project. Use the linked headers for the exact C types. The tables cover the inputs, outputs and state changes of each public function.

[Audio](#audio) · [Board and input](#board-and-input) · [Display and SPI](#display-and-spi) · [Game and view](#game-and-view) · [Examples](audio/README.md#basic-example)

[Complete manual and advanced examples](library/README.md) | [Hardware references](hardware/README.md)

## Program flow

1. **Initialize once.** Start the board clock and Timer1. Map SPI1, initialize the ST7796 and clear the renderer. Route OC1 to RP7 before enabling audio.
2. **Calibrate.** Keep both sticks centered. Sample the axes and switches every 5 ms. Start the clock and music after both players report ready.
3. **Advance play.** Every 20 ms at most, consume pending input, move the ships, allocate shots and resolve collisions. Use elapsed time for the 30-second countdown. Changes in accepted-shot and impact counters trigger sound.
4. **Draw a snapshot.** Copy both players and their shots before a frame. During LCD transfers the callback services the game without starting another draw. Timer3 mixes a new audio sample every 80 µs independently.
5. **Finish and restart.** A win, simultaneous elimination or timeout replaces the current sounds with the result cue. Release both switches after the banner appears. Press both after one second to clear the previous round and return to play.

See the [application loop](../code/app/main.c), [wiring and pin map](resources.md#wiring-diagrams) and [validation record](testing.md#integrated-game-validation).

## Audio

[Header](../code/audio/audio.h) · [Driver](../code/audio/audio.c) · [Audio library manual](audio/README.md) · [Game events](audio/integration.md#game-events) · [Basic](audio/README.md#basic-example) · [Advanced](audio/README.md#advanced-example)

Call the 11 device functions in the foreground. Initialize before playback. The driver owns Timer2, Timer3 and OC1. The board supplies the clock and maps the pin. No polling call is needed to generate sound.

| Function | Inputs | Result and behavior |
| --- | --- | --- |
| `audio_init()` | `instruction_hz` in Hz, nominally 16,000,000 | `bool`. Starts PWM and sampling, clears voices and restores default levels. Other clock values return false without changing playback. |
| `audio_reset()` | None | `void`. Stops all voices and restores the solo music gain. Retains volume and mute settings. |
| `audio_start_music()` | `track`, currently `AUDIO_TRACK_BATTLE` | `void`. Starts or restarts the looping melody and bass. An unknown track has no effect. |
| `audio_stop_music()` | None | `void`. Stops both music voices while active effects continue. |
| `audio_play_effect()` | `effect`, one of the eight [sound IDs](audio/README.md#effect-selection) | `bool`. True if accepted. False before initialization, for an invalid ID or when both slots have higher priority. There is no queue. |
| `audio_play_tone()` | `hz` 100–3000, `duration_ms` 1–5000 | `bool`. Requests a priority-4 sine tone. Returns false before initialization or for invalid arguments. |
| `audio_set_master_volume()` | `percent`, 0–100 | `void`. Scales both groups. Default 100%. |
| `audio_set_music_volume()` | `percent`, 0–100 | `void`. Scales melody and bass without restarting the track. Default 100%. |
| `audio_set_effect_volume()` | `percent`, 0–100 | `void`. Scales both effect slots, including the tone. Default 50%. |
| `audio_set_mute()` | `mute`, true or false | `void`. True silences the output. Voice timing continues. |
| `audio_is_playing()` | None | `bool`. True while any voice is active, even if muted or set to zero volume. |
| `audio_test_sample()` | None. Host builds only with `AUDIO_HOST_TEST` | `uint8_t`. Advances the same mixer by one sample and returns the duty code. Silence is 128. |

All volume arguments are unsigned bytes. Values from 101 to 255 clamp to 100. A muted track still loops, so stop the music before using `audio_is_playing()` to detect the end of an effect.

## Board and input

[Board](../code/board/board.h) · [ADC](../code/drivers/adc.h) · [Joystick](../code/joystick/joystick.h)

Use one foreground owner for ADC1 and joystick state. A `nowMs` timestamp is an unsigned 16-bit millisecond tick. Poll every 1–5 ms and use unsigned subtraction across wrap. Keep both sticks centered during startup.

### Board and ADC

| Function | Inputs | Result and behavior |
| --- | --- | --- |
| `board_clock_init()` | None | `void`. Waits for PLL lock, clears the tick counter and starts Timer1 at 1 ms per tick. |
| `board_millis()` | None | `uint16_t`. Returns milliseconds since clock initialization, wrapping every 65,536 ms. |
| `board_audio_pin_init()` | None | `bool`. Sets RB7 as an output and maps OC1 to RP7. Returns true if the mapping reads back correctly. |
| `board_inputs_init()` | `state` storage, `config` for two players, `instructionHz` 1,000,000–16,000,000 Hz, `nowMs` | `bool`. Configures ADC1 and six input pins, samples both players and initializes their state. On failure the state is unchanged, but hardware may already be configured. |
| `board_inputs_poll()` | Initialized `state`, `nowMs` | `bool`. Checks pin modes, then samples both players. A repeated timestamp skips conversion. Invalid state, pin conflicts or a read failure return false. |
| `adc_init()` | Actual `instructionHz` 1,000,000–16,000,000 Hz | `bool`. Configures ADC1 for single conversions. Rejects unsupported clocks before changing registers. |
| `adc_read()` | `channel` 0–5 or 9–12, writable `out` | `bool`. Writes 0–1023 counts on success. Invalid arguments, a disabled ADC or a conversion timeout leave `out` unchanged and return false. |

### Joystick processing

Each `raw` array holds two samples with X and Y in 0–1023 counts. Fire inputs are active low. A zero level means pressed and any nonzero level means released. Valid axes satisfy `minimum < center < maximum <= 1023`. The dead zone must be smaller than both distances from center to endpoint.

| Function | Inputs | Result and behavior |
| --- | --- | --- |
| `joystick_default_config()` | Writable `config` | `void`. Sets per-player axis limits, an 8-count dead zone, 20 ms debounce and 64 center samples. Ignores null. |
| `joystick_init()` | `state` storage, `config` with 1–32,767 ms debounce and 0–1,024 center samples, `raw`, `nowMs` | `bool`. Copies valid settings and samples, clears queues and counters and suppresses held presses. A sample count of zero preserves fixed centers. Invalid input leaves state unchanged. |
| `joystick_update()` | Initialized `state`, fresh `raw`, `nowMs` | `bool`. Updates centering, motion and press queues. Duplicate ticks succeed without changes. Invalid samples or state return false. Check each player's `ready` and `calibrationFailed` separately. |
| `joystick_get_player()` | `state`, `player` 0 or 1, writable `out` | `bool`. Copies one player's snapshot without consuming presses. Leaves `out` unchanged on failure. |
| `joystick_take_fire()` | `state`, `player` 0 or 1 | `bool`. Returns true only when it consumes one queued press. |
| `joystick_reset_fire()` | Freshly sampled `state`, `player` 0 or 1 | `bool`. Clears that player's queue. A held or pending press requires a debounced release before rearming. Invalid state or player returns false. |
| `joystick_set_calibration()` | `state`, `player` 0 or 1, `calibration` with valid axes and inversion flags | `bool`. Applies the new axes, ends centering and recomputes motion. Preserves queued presses. Rejects invalid input without changes. |
| `joystick_recalibrate()` | `state`, `player` 0 or 1 | `bool`. Restarts center averaging with zero motion and preserves queued presses. Returns false for fixed centers or invalid input. |
| `joystick_map_axis()` | `raw` ADC count, axis `calibration`, `deadzone` half-width in counts | `int16_t`. Returns rounded movement from −100% to +100%, clamped at the endpoints. The inclusive dead zone and invalid calibration return zero. |
| `joystick_button_init()` | Button `state` storage, `rawLevel` active low, `nowMs` | `void`. Seeds the stable and candidate levels without generating a press. Ignores null. |
| `joystick_button_update()` | Button `state`, `rawLevel` active low, `nowMs`, `debounceMs` 1–32,767 ms | `uint16_t`. Returns 1 once on a debounced press and 0 for release, hold or invalid input. |

To port input handling, keep [joystick.c](../code/joystick/joystick.c) and supply two raw samples from the new board. Scale the axes to 10 bits, normalize switch polarity and provide a wrapping millisecond clock. Adjust calibration and direction in `JoystickConfig`.

## Display and SPI

[Display pins](../code/board/board.h) · [SPI](../code/drivers/spi.h) · [ST7796](../code/display/st7796.h) · [Renderer](../code/display/renderer.h)

For reuse, initialize the board clock, then call `Siqi_PinsInit()`, `Siqi_SPI_Init()`, `Siqi_ST7796_Init()` and `Renderer_Init()` in order. Use foreground calls only. Follow `code/app/view.c` to capture a complete frame before drawing so input servicing cannot change it mid-transfer.

### LCD and bus

The panel is 320 × 480 pixels. The origin is at the top left, with x increasing rightward and y downward. Transfers are synchronous. Check `Siqi_SPI_HasError()` after drawing. On timeout, reinitialize SPI and the panel, reset the renderer and redraw the current state. The game has no automatic recovery.

| Function | Inputs | Result and behavior |
| --- | --- | --- |
| `Siqi_PinsInit()` | None | `void`. Maps SCK1 to RP8 and SDO1 to RP9. Sets RB10–RB12 for chip select, data/command and reset. Preserves RP7 and the joystick analog channels. |
| `Siqi_SPI_Init()` | None | `void`. Configures SPI1 as an 8-bit master with CKP = 0 and CKE = 1. Clears the error flag. |
| `Siqi_SPI_HasError()` | None | `uint8_t`. Returns 1 after a timeout until SPI initialization clears it, otherwise 0. |
| `Siqi_SPI_Transfer()` | `data` is one byte. | `uint8_t`. Returns the received byte. A timeout after 4,096 polls disables SPI1 and latches an error. Failed calls return 0, also a valid byte. |
| `Siqi_SPI_WriteBuffer()` | `data` points to `length` readable bytes. | `void`. Sends bytes in order until the first failure. A null pointer or zero length sends nothing. |
| `Siqi_ST7796_Init()` | None. Configure pins and SPI first. | `void`. Resets the panel and enables RGB565 output. |
| `Siqi_ST7796_SetService()` | `service` is a short, no-argument foreground callback or `NULL` to disable it. | `void`. Registers the callback. The LCD may remain selected during a call. Avoid drawing, SPI access and LCD pin changes in the callback. |
| `Siqi_ST7796_Service()` | None | `void`. Calls the registered callback once if present. The renderer also calls it while comparing pixels. |
| `Siqi_ST7796_FillRect()` | `x`, `y` are the origin in pixels. `w`, `h` are pixel dimensions. `rgb565` is a 16-bit color. | `void`. Clips the right and bottom edges. Skips empty rectangles and off-screen origins. Services the callback after groups of up to 192 pixels. |
| `Siqi_ST7796_FillScreen()` | `rgb565` is a 16-bit color. | `void`. Fills the panel using the rectangle routine. |
| `Siqi_ST7796_DrawSprite16()` | `x`, `y` are the origin in pixels. `sprite` is a 16 × 16 RGB565 array. `scale` is an integer from 1 to 10. | `void`. Draws an opaque square with sides of 16 × scale pixels. Services each output row. Skips null sprites, invalid scales and partial fits. |

### Renderer

Direct calls use player IDs 1 and 2. Frame indices 0 and 1 correspond to these players. Coordinates denote top-left pixels unless marked as a center. Valid 48 × 48 ship origins have x = 14–254 and y = 240–412 for P1 or 20–192 for P2. Valid 8 × 8 shot origins have x = 14–294 and y = 20–452. Use one wrapping 32-bit millisecond clock for all effects.

| Function | Inputs | Result and behavior |
| --- | --- | --- |
| `Renderer_Init()` | None. Call after LCD setup and before each match. | `void`. Clears the scene and pending results. Starts with full health, full energy and 30 seconds. |
| `Renderer_UpdateBackground()` | `round_ms` is elapsed round time in milliseconds. | `void`. Scrolls clouds when enabled. Stops on a result request. |
| `Renderer_SetHP()` | `player` is 1 or 2. `percent` is health from 0 to 100. | `void`. Caps health at 100. Updates the HUD with one heart per 25 percentage points, rounded up, or a bar when enabled. |
| `Renderer_SetHearts()` | `player` is 1 or 2. `remaining` is the heart count from 0 to 4. | `void`. Caps the count at four and updates HUD health. |
| `Renderer_SetEnergy()` | `player` is 1 or 2. `energy` is a percentage from 0 to 100. | `void`. Caps the value at 100 and updates the energy bar. |
| `Renderer_SetTimer()` | `seconds` is remaining time in whole seconds. | `void`. Displays up to 99 seconds for both players. |
| `Renderer_DrawFrame()` | `frame` points to a stable `RendererFrame` with both players, all eight shot slots each, inactive gaps and time. | `void`. Updates the HUD and changed regions. Hides out-of-bounds objects and ships with zero hearts. Ignores null frames and frames after a result request. |
| `Renderer_DrawShip()` | `player` is 1 or 2. `x`, `y` are a valid ship origin. | `void`. Shows the ship at that origin during play. |
| `Renderer_ClearShip()` | `x`, `y` are the displayed ship origin. | `void`. Removes any ship at that origin and restores the underlying scene. |
| `Renderer_MoveShip()` | `player` is 1 or 2. `old_x`, `old_y` are the previous origin. `new_x`, `new_y` are a valid ship origin. | `void`. Uses the last rendered position when the supplied previous origin is stale. |
| `Renderer_DrawBullet()` | `player` is 1 or 2. `x`, `y` are a valid shot origin. | `void`. Adds a shot during play. Skips duplicates for that player and requests beyond eight active slots. |
| `Renderer_ClearBullet()` | `x`, `y` are a shot origin. | `void`. Removes shots from either player at that origin. |
| `Renderer_SpawnSpark()` | `cx`, `cy` are the center in pixels within x = 14–301 and y = 20–459. `now_ms` is the current time in milliseconds. | `void`. Starts a 160 ms spark. Reuses slot zero if all four slots are busy. |
| `Renderer_DestroyShip()` | `player` is 1 or 2. `x`, `y` are its last valid ship origin. `now_ms` is the current time in milliseconds. | `void`. Removes the ship, clears its health and starts a 360 ms explosion. Keep its hearts at zero in subsequent frames. |
| `Renderer_UpdateEffects()` | `now_ms` is the current time in milliseconds. | `void`. Advances effects and displays a pending result when the last effect expires. Continue calling after the final hit. |
| `Renderer_ShowResult()` | `result` is `RENDERER_DRAW`, `RENDERER_P1_WIN` or `RENDERER_P2_WIN`. | `void`. Requests the result after the last frame. Defers the banner while effects are active. |
| `Renderer_ResultVisible()` | None | `uint8_t`. Returns 1 when the renderer enters result mode, otherwise 0. This flag does not verify panel output. |
| `Renderer_UpdateResult()` | `elapsed_ms` is milliseconds since the result request. | `void`. Animates fireworks in 180 ms phases once the result is visible. |

## Game and view

[Game header](../code/app/game.h) · [View header](../code/app/view.h)

| Function | Inputs | Result and behavior |
| --- | --- | --- |
| `game_init()` | Writable `g`, 16-bit millisecond timestamp `now` | `void`. Resets the match, places both ships and grants each 100 HP and 100 energy. |
| `game_update()` | `g`, `now` and writable `in[2]`. Axes range from −100 to 100. | `void`. Advances at most one step, consumes fire flags on that step and updates the match in place. Timeout takes precedence. A finished match stays unchanged. |
| `view_begin()` | None. Initialize the renderer before the first round. | `void`. Resets presentation state and clears the previous result before the new round starts. |
| `view_tick()` | Live match `live` and 16-bit millisecond timestamp `now` | `bool`. Draws a frame when due and updates effects. Returns true once the result is visible. |

To simulate a match without the display, link only `code/app/game.c`. Keep a separate `Game` object for each match. Preserve pending fire flags between calls until a step consumes them. Player index 0 controls the lower ship. The renderer uses player IDs 1 and 2.

## Implementation and sources

| Contribution | Scope |
| --- | --- |
| Hardware and evaluation | The team wired the audio circuit, checked playback and tuned the balance between music and effects. |
| Independently written code | **[Team confirmation pending]** Record the file or function, contributor and implementation detail for each independently written component. |
| AI-assisted work | OpenAI Codex assisted with the audio synthesizer and tests, joystick processing and board adapter, game integration, wiring figures and documentation. The source headers record module-specific attribution. |
| Earlier work | The application integrates the team's existing ST7796 renderer, joystick adapter and audio driver. It adds foreground servicing during transfers, snapshot-based rendering, game-event audio and a release-gated rematch. |

Hardware references include the [Microchip PIC24FJ64GA002 family data sheet](https://ww1.microchip.com/downloads/en/DeviceDoc/39881e.pdf) and the [Texas Instruments LM386 data sheet](https://www.ti.com/lit/ds/symlink/lm386.pdf). The project uses a 320 × 480 ST7796 display, two analog joysticks with push switches and two nominal 8 Ω speakers. The [pin map](resources.md#wiring-diagrams) documents this particular assembly.
