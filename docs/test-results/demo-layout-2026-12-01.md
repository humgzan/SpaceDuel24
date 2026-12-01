# Standalone demo and integration example layout validation

| Item | Value |
| --- | --- |
| Date | 2026-12-01, America/Chicago |
| Branch | puzehan/dual-player-input |
| Revision | 6858ed7 plus the demo/example layout changes, before the layout commit |
| Device | PIC24FJ64GA002 |
| Compiler / pack | XC16 2.10; Microchip PIC24F-GA-GB_DFP 1.11.479 |
| Host checks | Apple clang 21.0.0; -Wall -Wextra -Werror; address/undefined-behavior sanitizers |
| Hardware | No physical board used; hardware acceptance remains Not run |
| Demo clock | FRC, nominal FCY=4 MHz; no measured clock or physical timing claim |

The source reorganization and accompanying header/documentation were generated
with OpenAI Codex assistance. The demo main body is copied from Puzehan's
existing local dual-player test. Its test configuration is now scoped inside
the demo's SPACEDUEL_INPUT_DEMO guard. Team app/main.c, board/config_bits.c and
MPLAB project settings remain unchanged. The earlier internal-check refactor
remains local and is excluded from this layout commit; validation used the
already published input library at 6858ed7.

## Results

| Test | Status | Actual result |
| --- | --- | --- |
| BUILD-02, independent demo | Pass, build only | Four sources linked with the PIC24FJ64GA002 linker script, ELF and HEX generated; main and Timer1 ISR symbols present |
| Demo disabled by default | Pass, object inspection | Without SPACEDUEL_INPUT_DEMO, demo object has no main, Timer1 ISR or config sections |
| Moved example and new header | Pass, compilation | code/examples/dual_player_input.c compiles with XC16 and host clang |
| JOY-01..07 and fire-reset regression | Pass, injected samples | Existing dual-player software regression passes against the published library |
| BOARD-02/03, GAME-08 input boundary, example service | Pass, host mocks only | Moved example preserves timing, state, reset, failure and wrap behavior |
| Existing main/project preservation | Pass, source inspection | Copied main body matches local test; project source lists do not include demo/examples |
| Physical JOY/BOARD/INT/PERF acceptance | Not run | Must repeat on the actual two-controller board and integrated game |

The standalone image uses 5121 program bytes and 186 static data bytes with
these build settings. This is not the integrated game budget or a stack peak.
No binary, object, map, local config or host test entrypoint is uploaded.

## Independent CLI reproduction

From the repository root, on the validated Mac toolchain installation:

```bash
/Applications/microchip/xc16/v2.10/bin/xc16-gcc \
  -mcpu=24FJ64GA002 -omf=elf -O0 -Wall -Wextra -Werror \
  -mdfp=/Applications/microchip/mplabx/v6.35/packs/Microchip/PIC24F-GA-GB_DFP/1.11.479/xc16 \
  -DSPACEDUEL_INPUT_DEMO \
  code/demo/main.c code/board/board.c \
  code/drivers/adc.c code/joystick/joystick.c \
  -Wl,--script=p24FJ64GA002.gld,--stack=16,--stackguard=16 \
  -o /tmp/spaceduel24-input-demo.elf
/Applications/microchip/xc16/v2.10/bin/xc16-bin2hex /tmp/spaceduel24-input-demo.elf
```

Adjust only the installed compiler/device-pack paths when using another machine;
select the same target device/linker script. The recommended MPLAB setup and
Watch procedure are in [joystick-demo.md](../joystick-demo.md).

## Follow-up

Record raw ranges, center noise, button edge counts and simultaneous player
operation with actual wiring. Do not mark physical acceptance Pass from these
build/software results. Use the test IDs in [testing.md](../testing.md).
