# Fire reset bounce review regression

| Item | Value |
| --- | --- |
| Date | 2026-12-01, America/Chicago |
| Branch | puzehan/dual-player-input |
| Revision | PR head 880f5b5 plus main ae67c4d8ea0fac14a96f1a59c0cfd6321a321e26 and the local review fix, before the review-fix commit |
| MPLAB X | 6.35 |
| XC16 | 2.10 |
| Device pack | Microchip PIC24F-GA-GB_DFP 1.11.479 |
| Host compiler | Apple clang 21.0.0, C99, -Wall -Wextra -Werror; address/undefined-behavior sanitizers |
| Hardware | No physical board in this run; injected samples and host register/ADC models |
| Clock | Simulated uint16 millisecond timestamps; standalone build assumes FRC/FCY=4 MHz, not measured |
| Status | Original host reproduction Fail; fixed host/build checks Pass; physical checks Not run |

## Purpose

Address [review 4762185405](https://github.com/humgzan/SpaceDuel24/pull/3#discussion_r4762185405).
Do not rearm a held fire button from a single instantaneous high sample when
starting a new match. Preserve a genuine debounced release/press sequence.

## Setup and steps

1. Initialize two independent players with fixed calibrated centers.
2. Hold both keys low for 20 ms; each has one retained event.
3. For P1, submit one high sample at the match-reset timestamp, then call
   joystick_reset_fire(). Return low for at least 20 ms without a real release.
4. Verify no new P1 event, its debounced held state stays pressed, and P2's
   queued event and calibration/diagnostics are unchanged.
5. Submit a high release for 19 ms, then 20 ms; submit a new low press for
   19 ms, then 20 ms. Verify exactly one new event and no hold repeat.
6. Repeat across uint16 timestamp wrap; also test a pending low edge at reset,
   short release bounce and repeated resets, an already-confirmed release across a long timestamp
   wrap, and invalid reset arguments.

## Expected and actual

The published 880f5b5 implementation fails the no-new-event assertion after the
one-high-sample reset. The fixed implementation passes all committed regression
assertions with ASan/UBSan. It keeps the existing debounce state and adds one
internal per-player armed flag; public function names and signatures do not
change. Holding, raw bounce or a pending press cannot bypass release debounce.

Additional checks passed:

- Existing injected joystick regression and mocked board/integration wrapper.
- Latest main's audio host regression without modifying audio code.
- XC16 standalone demo build and HEX generation.
- XC16 combined input-demo/audio linkage, including Timer1 and Timer3 ISRs.
- Both preserved copies of the optional integration example compile.
- MPLAB production and SNAP debug builds in a disposable build copy using the
  unchanged local test main/config as the build harness. The feature tree's
  app/main.c and board/config_bits.c were not replaced.

Production/debug builds report 8541 program bytes; static data is 302 bytes
for production and 382 bytes for debug including debug reservations. These
include the synced audio module and test harness, not a runtime stack peak.

## Reproduction and evidence

```bash
python3 -m unittest discover -s tests/joystick -p test_fire_reset.py -v
```

The source is [fire_reset_regression.c](../../tests/joystick/fire_reset_regression.c).
The runner generates the host main only in a temporary directory; the test C
file does not define a firmware main. See [result summary](fire-reset-review-2026-12-01.txt).

## Integration and remaining hardware work

Latest main was merged into the input branch in the temporary validation repo.
Resource documentation retains both the 5 ms joystick schedule and Timer3's
12.5 kHz audio sample allocation; Timer2 is the fixed 62.5 kHz carrier.
Audio code and assets match main; no application main/config source is changed.

Physical JOY-06/07, GAME-08, BOARD-01/03, AUDIO-02, INT-01 and PERF-01 remain
Not run. Test actual switch bounce, display initialization and simultaneous
audio/input timing on the integrated board; record failures and retests using
the same IDs. The software fix and test additions were generated with OpenAI
Codex assistance and remain subject to human review.
