# Input module alignment validation

## Revision and tools

| Item | Value |
| --- | --- |
| Date | 2026-12-01, America/Chicago |
| Branch | puzehan/dual-player-input |
| Commit | e9685af plus local alignment edits at validation time; results recorded before the follow-up commit |
| MPLAB X | 6.35, command-line make |
| XC16 | 2.10 |
| Device pack | Microchip PIC24F-GA-GB_DFP 1.11.479 |
| Host compiler | Apple clang 21.0.0, arm64; C99, -Wall -Wextra -Werror |
| Sanitizers | AddressSanitizer and UndefinedBehaviorSanitizer |
| Hardware | No physical board used in this run; GPIO/ADC modeled for the host integration test |
| Clock | Local firmware test config assumes FCY=4 MHz; host tests simulate timestamps and 4/16 MHz forwarding; no physical timing measurement |
| Input wiring contract | P1 AN0/AN1/RB4; P2 AN4/AN5/RA4; external active-low fire pull-ups; SOSC disabled |

New alignment implementation, example and regression additions were generated
with OpenAI Codex assistance. Existing local edits were preserved. This record
follows the team's test IDs and distinguishes logic evidence from physical
acceptance. No team main, oscillator config, Timer ISR or MPLAB setting was edited.

## BUILD-02 - Compatibility builds

**Status: Pass (build only).**

Purpose: verify the revised library still compiles and links with the retained
local dual-player test entry, and the optional team wrapper compiles separately.

Setup: a temporary copy of code and the existing local MPLAB project, including
the unchanged test main/config; real repo build outputs were not overwritten.

Steps: run production make, then make TYPE_IMAGE=DEBUG_RUN; compile the example
with both host clang and XC16, using -Wall -Wextra -Werror for the example.

Expected: both firmware builds and both example compile checks exit zero.

Actual: all four commands exited zero. No compiler warning/error was reported.
Both firmware builds report 5121 program bytes; production reports 186 static
data bytes, debug reports 266 bytes including debug reservations. These are
local test-image numbers, not full game memory or runtime stack measurements.

## JOY-01 through JOY-07 - Injected input regression

**Status: Pass (software); physical repetitions remain Not run in this record.**

Purpose: preserve dual-player centering, shared deadzone, linear signed outputs,
independent buttons and retained events after adding the match-boundary API.

Setup: tests/joystick_test.c with injected JoystickRawInput[2] and simulated
uint16 millisecond timestamps. No hardware ADC is linked.

Steps: compile with the sanitizers using the command in the integration guide;
run the resulting executable. Existing assertions cover startup calibration,
axis endpoints, independent simultaneous presses, delayed/multiple consumption,
140-second holds, wrap, invalid input, calibration retries and queue saturation.
New assertions reset one player's queued events, check the other player and
calibration/diagnostic data remain intact, hold across reset, then release and
press again. Also reset during a not-yet-confirmed press and test invalid players.

Expected: one event per confirmed press, no old event after explicit reset,
no automatic repeat from an already-held or pending press, independent players.

Actual: all assertions and sanitizers passed.

## BOARD-02/03 and GAME-08 - Input boundary with mocked hardware

**Status: Pass (host contract only).**

Purpose: verify ADC channel order, GPIO directions, detection of display-style
analog-mode overwrite, and explicit clearing of old input events at a new match.

Setup: tests/input_integration_test.c links the real board adapter, joystick
logic and optional team wrapper. tests/mocks/xc.h models only the registers
used by board.c; ADC reads and the shared team clock are test doubles.

Steps: initialize using a 16 MHz parameter; call the wrapper every millisecond
and assert it samples every 5 ms, completes 64-sample centering at 320 ms, and
queues independent shots. Begin a new match while held, verify both queues are
empty and only a release/repress generates the next request. Force AD1PCFG to
0xFFFF, change TRIS, enable SOSC, or fail the second ADC read; verify failure,
no partial software state change and no silently rewritten shared modes.
Restore modes/ADC, check recovery; stop service and check stale-read rejection.
Repeat scheduling around uint16 wrap and initialize with a 4 MHz parameter.

Expected: four channels in order 0,1,4,5; unrelated analog bits preserved;
configuration conflict/ADC failure produces false; events survive faults but
are discarded at explicit match reset. Sampling uses shared time, with no
second timer/ISR. Old/stale input is rejected by the wrapper.

Actual: all assertions and sanitizers passed. This does not validate the real
screen initialization, PPS routes, physical clock, or game match state.

## Evidence and local validation

The host test entrypoints and mock headers are intentionally local-only and are not included in this branch. The result text records the local commands; the complete host harness cannot be rerun from this branch alone. The main-free example compile check is in [joystick-integration.md](../joystick-integration.md#13-软件验证与当前边界).
The checked example lives in [dual_player_input.c](../../code/examples/dual_player_input.c).
Results: [software-validation-2026-12-01.txt](software-validation-2026-12-01.txt).
Do not add tests/mocks to the MCU include search path or these host test mains
to the MPLAB firmware project.

## Physical acceptance remaining

| Test ID | Status | Procedure / evidence required |
| --- | --- | --- |
| BOARD-01 | Not run | Confirm actual FCY and measure shared 1 ms time base within team-agreed tolerance |
| BOARD-02 | Not run | Check actual six input directions, analog bits and final PPS mapping |
| BOARD-03 | Not run | Initialize the real screen after ADC; confirm analog bits stay intact and both sticks work |
| JOY-01/02 | Not run | Both sticks released; each center calibrates, movement stays zero in deadzone; record center/noise |
| JOY-03/04 | Not run | Measure both players' centers/endpoints and sign/range for light/full deflections; update P2 calibration as needed |
| JOY-05 | Not run | Simultaneous independent two-player movement |
| JOY-06/07 | Not run | Press/hold/release/repress both keys, independently and simultaneously; check count/event retention |
| GAME-08 | Not run | Restart actual game, reset input requests at boundary; verify no old shots or stale game objects appear |
| INT-01 / AUDIO-02 | Not run | Move/fire while actual rendering and audio run |
| PERF-01 | Not run | Measure typical/worst actual input/game/display intervals under rendering load; input target 5 ms |

The 5 ms host schedule test checks arithmetic only, not physical PERF-01.
No physical pass is inferred from compilation, mock registers or earlier
single-player raw readings. Add dated observations/screenshots/video using
these same IDs when the team runs the physical checks; keep failures and retests.

## Demo layout follow-up

The optional integration example has moved to code/examples/dual_player_input.c/.h. A guarded standalone firmware demo is now shared at code/demo/main.c; its test configuration is confined to that demo. The earlier build results above remain historical results from before the move. See [demo instructions](../joystick-demo.md) and [layout validation](demo-layout-2026-12-01.md).
