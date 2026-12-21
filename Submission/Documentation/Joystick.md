# Space Duel 24 joystick and ADC library

Two independent controllers turn four analog readings and two active-low switches into signed motion and queued fire events. The joystick functions also accept recorded samples for use without a board.

## Hardware and setup

[Parts, pin numbers and wiring](Hardware.md) · [Joystick API](../Source/code/joystick/joystick.h) · [ADC API](../Source/code/drivers/adc.h)

Use two [DIYables DIY-DIY-JOYSTICK-V2-2](https://diyables.io/products/joystick) sticks at 3.3 V. Route P1 X/Y to AN0/AN1 and P2 X/Y to AN4/AN5. Connect SW to RB4 for P1 and RA4 for P2. Each switch needs its own 10 kΩ pull-up to 3.3 V. Leave the secondary oscillator off.

For the [basic controller example](../Source/examples/basic/joystick_check.c), follow the [toolchain setup](../README.md#build-and-play) and add only that entry point and the four files below. Paths start at `Source/code/`.

- [board/board.c](../Source/code/board/board.c) and [board/config_bits.c](../Source/code/board/config_bits.c)
- [drivers/adc.c](../Source/code/drivers/adc.c) and [joystick/joystick.c](../Source/code/joystick/joystick.c)

## Program flow

1. Start the board clock, load defaults and call `board_inputs_init()`. Keep both sticks centered while the library averages the first 64 updates for each axis. Set `centerSamples = 0` to use fixed centers. During calibration, motion stays at zero and presses are ignored. If `calibrationFailed` is set, center the stick and call `joystick_recalibrate()` for that player.
2. Call `board_inputs_poll()` every 1–5 ms. The [board adapter](Game.md#board-api) reads all four axes before publishing the sample pair. After a failed read, clear stale commands and reinitialize.
3. Scale each side of the dead zone separately. With the default P1 X center of 507 and half-width of 8, counts 499–515 give zero motion before recalibration. Reverse an axis with `invertX` or `invertY`.
4. By default, a press or release must remain stable for 20 ms. Once the player is ready and `fireArmed` is true, each debounced press queues one event if space is available. Holding the switch does not repeat. If `pendingFire` is already 65,535, the next eligible press is discarded and sets `fireOverflow`. The flag stays set until reinitialization, even after the queue drains.

## Public API

Use one foreground owner. Player indices are 0 and 1. Times are unsigned 16-bit milliseconds. A raw switch level of zero means pressed. Check `ready` and `calibrationFailed` for each player before using motion.

### ADC1

| C signature | Arguments | Result and side effects |
| --- | --- | --- |
| `bool adc_init(uint32_t instructionHz);` | Actual instruction frequency in Hz, 1–16 MHz | True after single-conversion setup. An unsupported clock leaves ADC1 unchanged. |
| `bool adc_read(uint16_t channel, uint16_t *out);` | Channel 0–5 or 9–12 and writable out | True with 0–1023 counts. False on invalid input, disabled ADC or timeout. On failure out is unchanged. |

### Controller state

| C signature | Arguments | Result and side effects |
| --- | --- | --- |
| `void joystick_default_config(JoystickConfig *config);` | Writable config | Set P1 measured limits, P2 nominal limits, an 8-count dead zone, 20 ms debounce and 64 center samples. Ignore null. |
| `bool joystick_init(JoystickState *state, const JoystickConfig *config, const JoystickRawInput raw[JOYSTICK_PLAYER_COUNT], uint16_t nowMs);` | Writable state, two-player config, two raw samples and current tick | True after copying inputs and clearing queues. Require debounce of 1–32,767 ms and 0–1,024 center samples. Invalid input preserves state. |
| `bool joystick_update(JoystickState *state, const JoystickRawInput raw[JOYSTICK_PLAYER_COUNT], uint16_t nowMs);` | Live state, two raw samples and current tick | True on update or duplicate tick. False on invalid input. A successful update can still flag a bad center. |
| `bool joystick_get_player(const JoystickState *state, uint16_t player, JoystickPlayerInput *out);` | Live state, player and writable out | True after copying a snapshot without consuming events. Failure leaves out unchanged. |
| `bool joystick_take_fire(JoystickState *state, uint16_t player);` | Live state and player | True only when one queued press was removed. |
| `bool joystick_reset_fire(JoystickState *state, uint16_t player);` | Freshly sampled state and player | Clear that queue. A held switch must be released before rearming. False on invalid state or index. |
| `bool joystick_set_calibration(JoystickState *state, uint16_t player, const JoystickPlayerConfig *calibration);` | Live state, player and new axis settings | Apply valid limits, centers and inversion flags. Recompute motion and preserve presses. Invalid input returns false. |
| `bool joystick_recalibrate(JoystickState *state, uint16_t player);` | Live state and player | Restart averaging and suppress motion while preserving queued events. False for fixed centers or invalid input. |

### Axis and button helpers

| C signature | Arguments | Result and side effects |
| --- | --- | --- |
| `int16_t joystick_map_axis(uint16_t raw, const JoystickAxisCalibration *calibration, uint16_t deadzone);` | ADC count, minimum/center/maximum and dead-zone half-width in counts | Return −100 to +100 percent. Clamp at endpoints. Invalid calibration or any count inside the inclusive dead zone gives zero. |
| `void joystick_button_init(JoystickButtonState *state, uint16_t rawLevel, uint16_t nowMs);` | Writable state, raw level and tick | Seed the switch without a press. Ignore null. |
| `uint16_t joystick_button_update(JoystickButtonState *state, uint16_t rawLevel, uint16_t nowMs, uint16_t debounceMs);` | Button state, raw level, tick and debounce of 1–32,767 ms | Return 1 once for a stable press. Return 0 on release, hold or invalid input. |

## Basic usage

Run the controller example with both sticks released. Pause at the final `Nop()` after calibration. Inspect `player1Input` and `player2Input` in Watch. Expect `inputError == 0`, both players ready and no movement at rest.

Disable the unconditional breakpoint at the final `Nop()` in `joystick_check.c` so sampling can continue during debounce. Alternatively, use the condition `player1Input.pendingFire > 0`. Resume, press and hold P1 for more than 20 ms, then pause if needed. Check that `player1Input.pendingFire` is 1. Set `consumeP1Fire` to 1 in Watch and resume while holding the switch. Pause again and verify that the count stays at zero. Repeat with `player2Input` and `consumeP2Fire` for P2. If the axes respond but SW does not, check the pull-up and the raw switch level.

## Advanced usage

- [Peripheral diagnostics](../Source/examples/advanced/diagnostics.c) applies fixed P2 calibration and remeasures P1. Use the [display diagnostic build](Display.md#advanced-usage) and keep both sticks centered.
- [Game service](../Source/code/app/main.c) polls both players, consumes pending presses and discards restart presses at round boundaries.
- [Input replay](../Source/examples/advanced/input_trace.c) exercises the raw mapping and debouncer using fixed samples. Run from `Source/` with assertions enabled.

```sh
gcc -std=c99 examples/advanced/input_trace.c code/joystick/joystick.c -o trace
./trace
```

The last low edge occurs at 4 ms. Expect one event at 24 ms, full positive X motion and a successful exit.
