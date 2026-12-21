# SpaceDuel24 library

[Library.pdf](tex/Library.pdf) | [LaTeX](tex/Library.tex) | [HTML-friendly reference](../api.md) | [Hardware](../hardware/README.md) | [Test record](../validation/README.md)

Pages 2–7 cover startup, the foreground loop, basic checks and the complete game. Pages 8–18 give 63 signatures with inputs, outputs and call sites. The game uses the public frame interface. Lower-level calls are illustrated separately so the production target stays unchanged.

## Basic examples

See [Library.pdf, pages 4-5](tex/Library.pdf) for the exact MPLAB X file sets and [Hardware.pdf, page 3](../hardware/tex/Hardware.pdf) for the pin map. Press down on the joystick itself to close its built-in SW contact. Each joystick has its own digital input. No separate fire buttons are used.

| Entry point | What to observe | Host test |
|---|---|---|
| [Panel](../../examples/display/panel_check.c) | Red 48 by 48 square at (136, 216) on white. Check panel_fault. | RGB565 bytes, window limits, injected SPI error |
| [Joysticks](../../examples/joystick/main.c) | Center both sticks, inspect each axis, press and hold SW, consume, release and press again. | Both Watch snapshots and independent debounced events |
| [Tone](../../examples/audio/tone_check.c) | One 440 Hz tone for one second, then silence. | Mixer midpoint crossings, idle duty code and routing failure |

### Reproduce the checks

From the repository root with Python 3 and GCC on PATH, run `python tests/basic/run.py`. Each case checks the original entry point with host headers, then links and runs a test harness with the actual peripheral software and mocked hardware. Keep tests/basic/mock, BASIC_HOST_TEST and AUDIO_HOST_TEST out of all target projects.

### Build all three PIC24 images on Windows

Run [Check-XC16.cmd](../../tests/basic/Check-XC16.cmd) from Windows Explorer or enter the following in PowerShell at the repository root.

~~~powershell
.\tests\basic\Check-XC16.cmd --batch
~~~

This uses XC16 2.10 and the MPLAB X 6.35 PIC24F-GA-GB device pack 1.11.479 under Program Files. Adjust CC and DFP if the installation paths differ. The script prints the new output folder under TEMP. It saves build.txt and three executables (panel.elf, sticks.elf and tone.elf) without programming a board. Expect three PASS XC16 link lines and a final summary.

The [recorded run](../validation/media/xc16-basic.txt) used the same commands from a desktop launcher with different input and output directories. Both desktop builds succeeded. A restricted automation session returned Windows error 623 even for the compiler version check. The Python --xc16 option uses bundled device support and was not the path tested here. See [Validation.pdf, page 7](../../Submission/Documentation/Appendices/Validation.pdf) for target memory use and outstanding bench observations.

## Advanced examples

[Verification results and call sites](../../Submission/Documentation/Appendices/Validation.pdf) appear on pages 8-10. The [interactive source index](../validation/coverage.md) links each API to one caller. Run `python tests/advanced/coverage.py` to verify the index. After reviewing changes, use `--write` to refresh both matrix files and recompile Validation.tex. The check scans the current header format and example calls, without measuring runtime execution.

Run [Check-Advanced.cmd](../../tests/advanced/Check-Advanced.cmd) on Windows with the same XC16 and device pack as the basic checks. The printed TEMP directory contains diagnostics.elf and build.txt. The [desktop build](../validation/media/xc16-advanced.txt) used identical compiler arguments and different input and output folders. Neither script programs the board.

- [Production main](../../code/app/main.c) polls controls during LCD transfers, dispatches audio and starts rounds. [View](../../code/app/view.c) takes snapshots and manages effects and results.
- [Peripheral diagnostics](../../examples/advanced/diagnostics.c) uses the panel-check source list in [interfaces](../interfaces.md) plus code/display/renderer.c. Replace the example main. Do not include the game entry point. Hold sticks centered and watch diagnostic_stage for the SPI probe, calibration, drawing and completion.
- [Input replay](../../examples/advanced/input_trace.c) runs with assertions enabled. From the repository root run `gcc -std=c99 -Wall -Wextra -Werror examples/advanced/input_trace.c code/joystick/joystick.c -o trace` and execute the resulting program.
- [Mixer tests](../../tests/audio/test.c) include sound controls and the host-only sample path. Run `python tests/app/run.py` for all host configurations.

## Rebuild the manuals

Keep the repository layout for the wiring diagrams and prototype photos. In each tex directory run pdflatex twice on the local .tex file. Keep local builds separate from the original validation report in the submission appendix. The validation report includes the integrated board results on page 3 and the standalone checks on page 7.
