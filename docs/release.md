# Release checks

## Reproduce the host checks

Run `python tests/app/run.py` from the repository with Python 3 and GCC on PATH. This compiles temporary host executables. Keep tests, demos and examples outside the production target.

| Check | Result on December 17, 2026 |
|---|---|
| Rules and audio | Passed with GCC 9.5.0 C99, -Wall -Wextra -Werror. Includes full pool, simultaneous knockout, reset, both winners, wrap, timeout, gain and priority. |
| Panel slots and lettering | Passed in three background modes times two HUD modes. Checks sparse and full arrays, cleanup, every rotated PEACE pixel including four gaps, and ten fireworks updates. |
| Foreground integration | Passed in the same six modes. Simulated ADC, time and LCD with real game, view, controller, renderer and host mixer. Starts near rollover, reaches PEACE, releases and restarts, then wins with four hits. Synthetic time does not measure latency. |
| [Three basic examples](library/README.md#basic-examples) | Host syntax checks and all three GCC tests passed. Two desktop XC16 builds produced [identical ELF files](validation/media/xc16-basic.txt) for each example. Standalone board tests remain open. |
| Firmware | The [628f40f build record](validation/README.md) documents the production image and all ten passing team-reported hardware checks. |

## Board acceptance

1. Save the known working HEX and its commit, clock and build flags separately. Clean and build this revision. Record program memory, static data and peak stack separately.
2. Center both sticks. Test each axis and button independently. Check firing, collisions, audio and diagonal movement under load. Measure tick accuracy, Timer3 runtime and frame intervals. Log observed values.
3. Demonstrate both winners, the vertical blue PEACE banner, unobscured letters during fireworks and ten restarts without carried shots. Capture video on the exact candidate.
4. Compare the approved proposal against actual devices and behavior. Resolve [source attribution](contributions.md), then submit matching sources and headers, library documentation, slides and demo video. Rehearse a seven-minute presentation with individual explanations.

## Compatibility

Spark now stores impact coordinates only. Rebuild all translation units. No production caller needs the old frames field. Public function names and gameplay constants remain unchanged. A display stall can still skip movement steps and an SPI fault still needs recovery. Use the tested firmware if the candidate fails.
