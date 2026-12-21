# Firmware layout and board regression

Baseline for source comparison is feature/app-release at bba6061. Keep the previously working board image available for the demo. Record its actual revision or HEX checksum separately if known.

## What changed

- The application uses named GAME_ constants. Match rules and timings are unchanged. See game.h for the units and main.c for restart timing.
- board/pinmap.h assigns pins and channels. board/board.c owns startup, Timer1, the input adapter and both peripheral mappings. board/board.h declares the public calls. board/config_bits.c supplies the single configuration set.
- Replace siqi_pins.h with board.h, siqi_spi.h with spi.h and siqi_st7796.h with st7796.h in external projects. Keep the Siqi_ function names. Remove the old source entries before adding the replacements.
- The joystick example now uses the production clock and Timer1. Follow [example build instructions](interfaces.md) to keep alternative entry points out of the game.
- Run Doxygen with Doxyfile.app to generate the API reference. Review the [contribution record](contributions.md) with the team before submission.

## Checks before flashing

The host game and audio tests passed with python tests/app/run.py. The joystick reset harness passed with GCC without sanitizers. A mock-register link check covered the game, joystick, panel and display targets. These host checks cannot validate device configuration, timing, wiring or actual LCD output.

## PIC24 regression checklist

Use the same board and wiring as the working build. Record the tested commit, tool versions, observations and tester. See the [628f40f test record](validation/README.md) for build evidence and the completed functional tests.

| Check | Expected observation | Status |
|---|---|---|
| Build, program and start | Enter two-player play | Pass, team report and image verification |
| Power cycle with sticks centered | Stable display and no unintended motion | Pass, team report |
| Move both sticks and fire while music plays | Correct players, movement limits, visible shots and audible effects during display updates | Pass, team report |
| Win once with each player | Four unblocked hits end a round, correct winner and readable WIN and LOSE letters from each side | Pass, team report |
| Time an idle round with a stopwatch | About 30 seconds to PEACE, no reset during the round | Pass, approximately 30.38 s by hand |
| Restart on the result screen | Release both buttons, wait at least one second after the result appears and hold both switches. Full health, energy and time return without a stray shot | Pass, team report |

If a check fails, keep the working release for the presentation and record the first failing step.
