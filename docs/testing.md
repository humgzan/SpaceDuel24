# Testing

> [Production build and ten hardware tests, 628f40f](validation/README.md). Earlier test records below retain their original scope.

> Current input validation: [2026-12-01 record](test-results/input-alignment-2026-12-01.md).
> Software/mock results and physical checks are recorded separately. Test entry points stay outside the firmware target.

Use this document to define repeatable tests and record their results.

Run module tests first, then test the modules together. Use the same test ID when repeating a test after a fix.

The tables define planned coverage. See [integrated game validation](#integrated-game-validation) for the current build and board results.

## 1. Test rules

- Test the commit or working revision described in the record.
- Record the compiler, device pack, clock, and relevant wiring.
- Separate a successful build from a successful hardware test.
- Compare actual behavior with the expected result.
- Keep failed results and add a retest record after the fix.
- Link screenshots, videos, logs, or measurements when they help verify the result.
- State which tests were run in the PR.

For code that changes pins, clocks, timers, or shared interfaces, repeat tests for every affected module.

## 2. Status values

| Status | Meaning |
| --- | --- |
| Not run | The test has not been executed |
| Pass | The observed result meets the expected result |
| Fail | The observed result does not meet the expected result |
| Blocked | Missing hardware, code, or another issue prevents execution |

Write the blocking reason for a `Blocked` result.

## 3. Test record template

Copy this section for each test run.

### TEST-ID — Short test name

| Item | Value |
| --- | --- |
| Date | YYYY-MM-DD |
| Branch | Branch name |
| Commit | Commit hash, with local changes noted if present |
| MPLAB X | Version |
| XC16 | Version |
| Device pack | Name and version |
| Hardware | Board, display, and relevant connections |
| Clock | Confirmed or assumed FCY |
| Status | Not run |

#### Purpose

Describe the behavior being checked.

#### Setup

List the starting state, wiring, and test inputs.

#### Steps

1. Describe an action.
2. Describe the next action.
3. Describe what to measure or observe.

#### Expected result

State the required behavior and any numerical tolerance.

#### Actual result

Not run.

#### Evidence

Add a repository-relative link to the log, image, video, or measurement.

#### Follow-up

Record the issue, fix, and retest reference if needed.

## 4. Build and board tests

| ID | Test | Expected result |
| --- | --- | --- |
| BUILD-01 | Clone into a new directory and open `SpaceDuel24.X/` | Sources and logical folders resolve through relative paths |
| BUILD-02 | Clean and Build with the agreed tool versions | Build completes and warnings are reviewed |
| BOARD-01 | Check clock and shared time base | Measured timing agrees with the configured values within the agreed tolerance |
| BOARD-02 | Check pin modes and PPS | Analog inputs and peripheral routes match `resources.md` |
| BOARD-03 | Initialize the display after ADC setup | Joystick channels remain configured as analog inputs |

## 5. Joystick tests

| ID | Test | Expected result |
| --- | --- | --- |
| JOY-01 | Start with both joysticks released | Each axis calibrates to its own center |
| JOY-02 | Leave both joysticks released | Processed movement remains zero within the dead zone |
| JOY-03 | Move each axis in both directions | Output sign and range match the header agreement |
| JOY-04 | Compare small and large deflections | Sensitivity follows the selected curve |
| JOY-05 | Move both players simultaneously | Both input states update independently |
| JOY-06 | Press, hold, release, and press a fire button again | One event per debounced press, with the next press detected after release |
| JOY-07 | Repeat JOY-06 for both players | Each button keeps independent debounce state |

Use injected samples for repeatable logic tests when possible. Repeat the relevant checks with physical joysticks.

## 6. Game tests

| ID | Test | Expected result |
| --- | --- | --- |
| GAME-01 | Start or reset a match | Positions, health, projectiles, timer, and result state reset |
| GAME-02 | Move players toward all boundaries | Players stay within their allowed area |
| GAME-03 | Fire with a free projectile slot | A projectile appears with the correct position and direction |
| GAME-04 | Fill the projectile pool and fire again | The documented full-pool behavior occurs without writing outside the pool |
| GAME-05 | Move a projectile into and past a target | Hits and misses follow the collision rule |
| GAME-06 | Remove a player's remaining health | The correct win/loss result occurs and the match ends once |
| GAME-07 | Let the 30-second countdown finish | The documented timeout result occurs |
| GAME-08 | Restart after a finished match | No stale bullets, results, or input events carry into the new match |

Test the game with known inputs and time values before depending on the screen.

## 7. Display and audio tests

| ID | Test | Expected result |
| --- | --- | --- |
| DISP-01 | Initialize and draw basic colors | Orientation, color order, and dimensions are correct |
| DISP-02 | Draw sprites and rectangles near edges | Clipping or rejection matches the function contract |
| DISP-03 | Move both ships and several bullets | Moving objects leave no unwanted trails or erased neighboring objects |
| DISP-04 | Update timer, health, and result banners | Both player views show the game state correctly |
| DISP-05 | Request a zero-sized rectangle or invalid scale | The operation follows the documented input handling |
| AUDIO-01 | Play a known note | Frequency and duration agree with the configured values |
| AUDIO-02 | Play music while moving and firing | Input and game updates continue |
| AUDIO-03 | Request overlapping sound events | Playback follows the agreed sound priority |
| AUDIO-04 | End and restart a match | Music and effects return to the correct state |

## 8. Integration and performance tests

| ID | Test | Expected result |
| --- | --- | --- |
| INT-01 | Move and fire with both players while music plays | Inputs, graphics, collisions, and audio work together |
| INT-02 | Run a full 30-second match | Countdown follows elapsed time despite changing rendering load |
| INT-03 | Run at maximum projectile count with effects | Timing stays within the agreed budget, or missed targets are recorded |
| INT-04 | Run at least ten consecutive matches | No unexpected reset, stuck input, or stale game state |
| MEM-01 | Inspect the build output and map file | Static memory usage fits the budget |
| MEM-02 | Check stack demand under the heaviest tested load | Stack use fits the allowance with margin |
| PERF-01 | Measure input, game, and display update intervals | Results meet the targets in `resources.md` or document required changes |

Measure performance on the full integrated build. Record typical and worst observed intervals and the measurement method.

## 9. Result summary

Add a row after each recorded test run.

| Date | Test ID | Commit | Status | Evidence or record |
| --- | --- | --- | --- | --- |
| 2026-12-16 | Integrated production build and host regressions | `80cacf1` | Pass | [Validation](#integrated-game-validation) |
| 2026-12-16 | Integrated board and timing checks | `80cacf1` | Not run | [Bench checklist](#integrated-game-validation) |

Keep evidence under `docs/test-results/` when needed. Use filenames that include the test ID and date.

A hardware test marked `Not run` or `Blocked` remains pending. Include that status in the PR so the team can decide what is ready to merge.

## Input alignment results - 2026-12-01

Revision: e9685af plus uncommitted local input alignment edits. Records and
evidence follow the template above; host/mock passes do not establish physical
passes. Existing main, timer ISR, chip config and local project settings were
preserved. New regression mains are host-only and are not firmware sources.

| Date | Test ID | Commit | Status | Evidence or record |
| --- | --- | --- | --- | --- |
| 2026-12-01 | BUILD-02, local test image and example | e9685af + local edits | Pass, build only | [Record](test-results/input-alignment-2026-12-01.md) |
| 2026-12-01 | JOY-01 through JOY-07 | e9685af + local edits | Pass, injected samples only | [Results](test-results/software-validation-2026-12-01.txt) |
| 2026-12-01 | BOARD-02/03, GAME-08 input boundary | e9685af + local edits | Pass, mocked hardware only | [Record](test-results/input-alignment-2026-12-01.md) |
| 2026-12-01 | BOARD-01/02/03, JOY-01 through JOY-07 physical | e9685af + local edits | Not run | [Hardware checklist](test-results/input-alignment-2026-12-01.md#physical-acceptance-remaining) |
| 2026-12-01 | GAME-08, INT-01, AUDIO-02, PERF-01 physical | e9685af + local edits | Not run | [Hardware checklist](test-results/input-alignment-2026-12-01.md#physical-acceptance-remaining) |

## Fire-reset review regression - 2026-12-01

Review [4762185405](https://github.com/humgzan/SpaceDuel24/pull/3#discussion_r4762185405)
identified a real GAME-08/JOY-06 edge case: a single high sample at reset could
replace a debounced held state and produce a stale shot after returning low.
The fix preserves debounce state, clears pending events and rearms only after
a confirmed release. Already-confirmed released keys remain armed.

| Date | Test ID | Revision tested | Status | Evidence |
| --- | --- | --- | --- | --- |
| 2026-12-01 | JOY-06 / GAME-08 bounce regression, original | 880f5b5 | Fail, host reproduction | [Record](test-results/fire-reset-review-2026-12-01.md) |
| 2026-12-01 | JOY-06/07 / GAME-08 bounce regression, fixed | 880f5b5 + main ae67c4d + review fix | Pass, host only | [Record](test-results/fire-reset-review-2026-12-01.md) |
| 2026-12-01 | BUILD-02, XC16 production/SNAP debug and demo | Same fixed revision | Pass, build only | [Results](test-results/fire-reset-review-2026-12-01.txt) |
| 2026-12-01 | Existing joystick/board wrappers and audio | Same fixed revision | Pass, host only | [Results](test-results/fire-reset-review-2026-12-01.txt) |
| 2026-12-01 | JOY-06/07 / GAME-08 physical reset bounce | Same fixed revision | Not run | Requires physical board and full game |
| 2026-12-01 | BOARD-01/03, AUDIO-02, INT-01, PERF-01 | Same fixed revision | Not run | Requires actual clock, display, audio and measured timing |

Run the committed regression from the repository root:

```bash
python3 -m unittest discover -s tests/joystick -p test_fire_reset.py -v
```

The C regression has no main. The Python runner creates a temporary host entry
and executable; none are added to the firmware. Timer1 remains the shared 1 ms
clock, joystick polling remains 5 ms, and main's Timer2/Timer3 audio allocation
is preserved. The team application main and both standalone demo files are
unchanged. Physical checks remain Not run, not inferred from software passes.

## Display review for PR #10 (2026-12-16)

Tested the display changes based on f776c70 with GCC 14.2.0 (C99, warnings
as errors). The app at fdf5bee uses eight projectile slots per player. Copy
all eight active flags and coordinates per player, even across gaps. Rebuild
all callers because the size of RendererFrame changed.

| Check | Result | Evidence and remaining work |
| --- | --- | --- |
| Host framebuffer | Pass | Slot 7 alone for each player, all 16 shots, movement and pixel-exact cleanup. No full clear after initialization. |
| Local host simulation | Pass | 500 frame comparisons per combination, diagonal motion across a shot, spark cleanup, two winner orientations, timeout and fireworks. Tested all three backgrounds with hearts and with the optional red bar. |
| Cloud traffic | Host estimate | At 40 ms intervals over 30 s, clouds alone cost 915,876 bytes total, peak 3,276 per update (11 bytes/window plus 2/pixel). Both solid modes issued zero background writes. This excludes CPU time, ships and shots. |
| Project and SPI | Pass on host | Parsed project XML. Linked pins, SPI, LCD and renderer against mock registers. Held SPIRBF low, checked timeout, CS release, suppressed writes and recovery after reinitialization. |
| XC16 and link | Blocked | XC16 unavailable here. Target PIC24FJ64GA002, XC16 2.10, PIC24F-GA-GB_DFP 1.11.479. No target build or map yet. |
| Board timing and flicker | Not run | PIC24 and ST7796S required. Follow the comparison below before closing #8 or #11. |

### Repeat the slot regression from the repository root

Use a temporary host entry point. Repeat with each background flag below and
with both values of -DRENDERER_HP_BAR (default 0, optional bar 1).

```sh
tmp=$(mktemp -d)
echo 'int renderer_slots_test(void); int main(void){return renderer_slots_test();}' > "$tmp/main.c"
cc -std=c99 -Wall -Wextra -Werror code/display/renderer.c tests/display/renderer_slots.c "$tmp/main.c" -o "$tmp/slots" && "$tmp/slots"
```

RAM estimate assuming two-byte alignment and 16-bit int on target. A shot
uses 6 B, a player 54 B and a caller frame 110 B (+48 B). Two scenes use
360 B (+96 B) and 60 dirty rectangles use 480 B (+128 B). The capacity
increase therefore costs 224 B static plus 48 B per caller frame. Both solid
modes save 120 B of scene and rectangle storage compared with scrolling.
The two temporary row buffers still use 192 B on the stack. These are partial
estimates. Check the linked map and stack headroom with the app and ISRs.

### Production and standalone builds

- Open SpaceDuel24.X and Clean and Build after syncing. Check board, spi, st7796 and renderer in the build log. The LCD includes the SPI
  header relative to its source. No machine-specific include path is needed.
- Only code/drivers/spi.c owns SPI1. Initialize Siqi_PinsInit, Siqi_SPI_Init, Siqi_ST7796_Init and
  Renderer_Init in order. Check Siqi_SPI_HasError after display operations.
  A timeout disables SPI1 and latches the fault. Report the fault to the app.
  To recover, reinitialize SPI, LCD and renderer and submit a complete scene
  from app state. Avoid an unbounded retry loop.
- The original display-only review preceded integration. The game target now links `main.c`, `game.c`, `view.c` and `config_bits.c` with a single Timer1 service in `board.c`.

- Standalone targets replace the game entry point. See [target source lists](interfaces.md#standalone-targets). They now use the shared board tick.

### Board comparison

Use default scrolling, then -DRENDERER_ENABLE_CLOUDS=0 for solid light blue,
then -DRENDERER_WHITE_BACKGROUND=1 for solid white. White overrides clouds.
Clean and rebuild each variant. Run the same 30 s sequence at the same clock
with two moving ships and multiple shots. Time the full render step with a
free diagnostic pin and logic analyzer or an independent timer. Record
median and worst frame times and missed 40 ms demo deadlines per mode.
Reverse diagonally across a shot and a cloud. Check for trails, HUD damage
and flicker in both HUD modes. Repeat for both wins and timeout.

## Integrated game validation

On 2026-12-16, revision `80cacf1` combined the game loop at `5f28482` with the updated display driver from `010ff0f`. The foreground callback may service input and advance the match during LCD transfers. Only the outer loop draws frames.

### Display and audio update (2026-12-16)

Revision `9ee8b23` includes the clockwise PEACE banner from `f7b7c55`. Revision `fbef4b5` merges `f82b5c2` and updates the demo, circuit and exports. The game retains its soft limiter and 100/100/50 mix.

| Check | Result | Evidence |
| --- | --- | --- |
| XC16 2.10 production build | Pass | The same toolchain and flags as below produced 18,699 bytes of program memory and 1,548 bytes of static data. Rebuilding after the audio merge produced an identical HEX. |
| Result display | Pass | The old horizontal text check failed after rotation. The updated framebuffer test verified the centered 48 × 228 px banner, 12 px gaps and clear fireworks in three backgrounds with both HUD styles. Both win banners passed. |
| Game and inputs | Pass | Eleven simulated rounds covered both winners, timeout, simultaneous elimination and timer rollover. The foreground test exercised all 16 shots and a held-button rematch. The maximum simulated poll gap was 5 ms. |
| Audio | Pass | GCC checked the default gains, soft limiter and effect priorities. XC16 built the [standalone demo](../examples/audio/audio_demo.c) separately with warnings as errors. |
| LTspice 26.0.2 | Pass | The 9.5 s averaged model produced 0.317 V RMS and 25.12 mW total across 4 Ω. Both [WAV files](audio/examples.md#examples-and-recordings) matched the regenerated files byte for byte. A separate 1.28 ms switching run gave 62.5 kHz. |

The LM386 model approximates electrical behavior. Board timing, clipping, load current and acoustic output still require [bench checks](audio/integration.md#bench-checks).

### Earlier host checks

- GCC 9.5.0 with C99 and warnings as errors passed the eight-slot display regression,
  game timing across wrap, energy, both winners, cancellation and boundaries.
- A foreground harness used simulated time, ADC and LCD with `AUDIO_HOST_TEST`. Starting near tick 60000, the game reached PEACE and restarted after release and a second press. No shot carried over. Four P1 shots 500 ms apart produced a P1 win.

### Production build and host regressions at `80cacf1`

| Check | Result | Evidence |
| --- | --- | --- |
| XC16 production build | Pass | MPLAB X 6.35 makefile, XC16 2.10, PIC24F-GA-GB_DFP 1.11.479, `-O1`. A fresh build produced the ELF and HEX. The command line skipped missing IDE flag stamps. |
| Link map | Pass | 18,738 bytes of program memory and 1,548 bytes of static data. One entry point, one Timer1 ISR and one Timer3 ISR. Runtime stack peak remains unmeasured. |
| GCC 13.2.0 host tests | Pass | Joystick fire reset, mixer and eight-slot renderer in scrolling, solid and white modes. |
| Local game harness | Pass | Eleven rounds covered clock rollover, timeout, wins, simultaneous elimination, shot rejection, clashes and reset. |
| Local foreground harness | Pass | Simulated inputs and SPI exercised all 16 shots, result transitions and a rematch with held buttons. The SPI stub always succeeded. |

### Library reuse checks

- Matched all 63 declarations in the ten public headers to [API entries](api.md), including the host-only mixer hook.
- Compiled and linked the [basic](audio/README.md#basic-example) and [advanced](audio/README.md#advanced-example) audio examples separately for the PIC24FJ64GA002 with XC16 2.10, `-O1` and warnings treated as errors. The advanced example calls all 11 target functions and all eight effect IDs.
- Used the real mixer and a simulated millisecond clock to check a one-second tone, priority rejection and replacement, mute, resume, timer rollover and the final return to silence. These checks exercise sample timing and logic on the host.

### Board checks

On December 17, Jason Zhang reported all ten [628f40f functional checks](validation/README.md) passed. The stopwatch reading was approximately 30.38 s. The broader checklist below also includes simultaneous elimination and instrument measurements that these checks did not establish. Use the [wiring diagrams](resources.md#wiring-diagrams) and the production build.

1. Center both sticks at startup. Verify each axis, independent fire, shot cancellation and sound during simultaneous input.
2. Check both winners, timeout and simultaneous elimination. Release both buttons after the banner appears. Press both after one second and check that the new round starts without a carried shot.
3. Measure the Timer1 tick, OC1 carrier on pin 16, worst Timer3 runtime and actual frame intervals under load. Check the peak stack depth.
4. Check `Siqi_SPI_HasError()` if the screen stops updating. A timeout latches the fault. The application does not automatically reinitialize SPI or the display.
