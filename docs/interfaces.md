# SpaceDuel24 library guide

Combine a scene renderer, calibrated two-player controls and a PWM music and effects mixer. Each library has its own C header. [Function reference](api.md) | [Program flow](architecture.md) | [Pin table](resources.md)

## Board and build

Use the [Microchip PIC24FJ64GA002](https://www.microchip.com/en-us/product/PIC24FJ64GA002), ST7796S SPI panel in 320 by 480 portrait mode, two analog joysticks with active-low fire switches, and a PWM audio stage. See [audio details](audio/integration.md). See the [prototype parts list](hardware/README.md) for ordering details and data sheets.

| Device | Assignment |
|---|---|
| Axes | P1 AN0/AN1 and P2 AN4/AN5. Center both on startup. |
| Built-in joystick SW | P1 RB4 and P2 RA4 with external pull-ups to 3.3 V and common ground |
| TFT | SCK RB8, MOSI RB9, CS RB10, DC RB11, RESET RB12 |
| Audio | OC1 on RP7, Timer2 PWM and Timer3 samples |
| Programmer | PGx1 |

Open SpaceDuel24.X with XC16 2.10 and PIC24F-GA-GB_DFP 1.11.479. Select the programmer for hardware. Include exactly one main, configuration unit and Timer1 ISR. Clean and build after changing flags or game.h.

## Basic examples

[Build and test all three examples](library/README.md#basic-examples). Push the stick shaft down to close SW. The board has no separate fire buttons.

[Panel check](../examples/display/panel_check.c) replaces code/app/main.c in a separate project copy. Keep the other production modules. Expect a centered red square on white. Inspect panel_fault in the debugger. Zero only means no SPI timeout. Verify the actual pixels visually.

## Advanced example

[Production main](../code/app/main.c) runs a two-player match. Move each ship in its half and press once per shot. Each accepted shot costs 25 energy. Restore one per game step. Opposing shots cancel before ship damage. Four 25 HP hits end the round. A simultaneous knockout or timeout gives PEACE. Release both buttons after the banner and hold both together after one second to restart.

1. Initialize clock, TFT pins, SPI, panel and renderer. Route OC1 and initialize audio. Set joystick defaults. Register the LCD service hook last.
2. Use 0 and 1 for input and frame indices. Direct drawing calls use IDs 1 and 2. Hold a queued press until a step consumes it. Trigger sound on accepted shots only.
3. Supply two commands and wrapping ms time to game_update. Ship origins use x 24..248 and y 240..404 or 28..192. The view converts HP to hearts and copies inactive slots too.
4. Run view_tick through play and results. Submit zero hearts before destruction. Continue effects until the banner appears. Measure restart delay from actual visibility.
5. For subsystem features see the [input demo](../examples/joystick/main.c), [audio tests](../tests/audio/test.c), [display demo](../tests/display/main_display_test.c) and [eight-slot example](../tests/display/renderer_slots.c). Run separately. A full frame replaces manual scene edits.

For reuse, supply raw samples to joystick_init and joystick_update or run game.c with your own command source. Use audio_play_tone after successful setup to isolate the sound path. Low-priority effects may be rejected. An SPI timeout latches until Siqi_SPI_Init. Reinitialize the panel and redraw before trusting the display. The current application needs a reset for recovery.

## Standalone targets

Use a separate project per example. For the following three targets, use board.c, config_bits.c, drivers/adc.c and joystick/joystick.c from code/. All share the 16 MHz instruction clock. Each target supplies exactly one main. Do not add app/main.c or the old 4 MHz configuration.

| Entry point | Additional sources under code/ | Expected result |
|---|---|---|
| examples/joystick/main.c | None | Inspect player1Input and player2Input after calibration. This example polls at 1 ms. |
| examples/display/panel_check.c | drivers/spi.c and display/st7796.c | White panel with centered red square |
| tests/display/main_display_test.c | drivers/spi.c, display/st7796.c and display/renderer.c | Two winners and the vertical PEACE banner in rotation |

The optional examples/joystick/dual_player_input.c snippet needs a caller-supplied team_now_ms function. It has no entry point. Build the separate audio example as described in the audio manual.
