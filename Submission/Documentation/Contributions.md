# Code contributions and AI use

## Prior work and original contributions

The proposal compared two common game designs. In [two-player Arduino Pong](https://projecthub.arduino.cc/bruno_opaiva/pong-game-for-2-players-2e30f5), each paddle moves along one axis. [Rob Cai's Arduino shooter](https://blog.arduino.cc/2022/07/06/this-small-space-invaders-game-runs-on-an-arduino-nano-with-a-salvaged-crt-display/) uses separate buttons for movement and firing. Space Duel 24 gives each player a two-axis joystick with a built-in fire switch. Both ships can move and fire at the same time.

[Voja Antonic's PIC24 console](https://hackaday.io/project/5574-single-chip-game-console) mixes five audio channels with a resistor network. Space Duel 24 mixes four voices in software on the PIC24FJ64GA002 and drives one PWM pin. Two slots handle simultaneous effects while the melody and bass continue. The mixer lowers the music during effects and limits peaks.

## Game and integration — Jason Zhang

Zhang created the team repository and set up the initial MPLAB X project and source tree. He documented how the application, board support, peripheral drivers, display, input and audio modules would divide the work. This gave teammates a common structure for developing their modules in parallel.

Zhang designed the movement, firing, damage and timing rules. Xu built the first integrated version. Zhang tested the assembled system and supplied the parts list, photographs and demo recording. He measured one 30-second round at approximately 30.38 seconds by hand. The [validation report](Appendices/Validation.pdf) separates hardware observations from software checks.

### Independently written code

Zhang wrote the original gameplay constants, configuration macros and data structures in [game.h](../Source/code/app/game.h). He wrote the first versions of game initialization, firing, energy management, collision detection, health updates and win and draw conditions in [game.c](../Source/code/app/game.c). He also wrote the initial application loop in [main.c](../Source/code/app/main.c).

### AI-assisted implementation and revisions

OpenAI Codex revised Zhang's initial loop and game routines, including projectile slot reuse, energy recovery, collision handling and match outcomes. The revised collision code checks shots at launch and after each pixel of movement.

Based on Zhang's specifications, Codex helped implement movement and screen boundaries, Timer1-based timing, input polling and library integration. It also helped implement [rendering snapshots](../Source/code/app/view.c) and the LCD service callback, debug the application and prepare examples, documentation, validation records and presentation materials.

## Display — Siqi Chen

Chen developed the [display subsystem](Display.md) and adjusted the orientation and spacing of the draw message. The renderer compares two 48-pixel strips and sends only changed runs of pixels. This avoids storing a 300 KiB frame in 8 KiB of RAM.

### Independently written code

Chen has yet to confirm which parts of the panel driver and renderer were independently written. The sources of the panel initialization sequence, fonts and sprites also need confirmation.

### AI-assisted implementation and revisions

OpenAI Codex helped move TFT pin assignments into the shared board layer and integrate the LCD service callback. It also helped review display behavior and revise comments. The [ST7796S data sheet](https://www.lcdwiki.com/res/MSP4021/ST7796S-Sitronix.pdf) documents the controller commands and pixel format.

## Joysticks and ADC — Puze Han

Han specified the input hardware and supplied measurements of the minimum, center and maximum ADC counts for player 1. The X readings were 0, 507 and 1022. The Y readings were 0, 504 and 1018.

### Independently written code

Han has yet to confirm whether any input routines were independently written.

### AI-assisted implementation and revisions

OpenAI Codex helped implement the [ADC driver](../Source/code/drivers/adc.c), [board input adapter](../Source/code/board/board.c), [joystick processing](../Source/code/joystick/joystick.c) and tests. The driver scales each side of center separately and filters switch bounce. Each player has a separate queue for short presses between game steps.

## Audio — Justin Xu

Xu designed the audio architecture, assembled the speaker circuit and tuned the mix on the board. He connected the display, audio events and restart controls in the first integrated version of the game.

### Independently written code

Xu wrote the original public API in `audio.h` and defined the driver constants, enums and data structures. His first implementation in `audio.c` handled initialization, start, stop, mute and separate volume controls for the master output, music and effects.

Xu configured GPIO, PPS, Timer2, Timer3, interrupts and OC1 PWM output. He connected game events to the audio API.

### AI-assisted implementation and revisions

OpenAI Codex helped implement direct digital synthesis, four-voice mixing, amplitude envelopes and pitch sweeps. It helped optimize fixed-point arithmetic in the sample interrupt and revise the game integration. It also assisted with standalone examples, software tests, LTspice automation and waveform analysis.

The first mixer used fixed gains and clipped peaks. Codex helped add automatic music gain control and a soft limiter. Music fades down in about 3 ms when effects start and recovers in about 12 ms after they end. The limiter compresses the part of each peak that exceeds 100 counts from the PWM midpoint.

Codex reviewed formatting, clarified variable names, refined comments and split waveform generation and pitch updates into inline functions. The firmware image and all 223,125 samples from two demo sequences matched the version before this cleanup.

**Audio references**

- [Microchip PIC24FJ64GA002 data sheet](https://ww1.microchip.com/downloads/en/DeviceDoc/39881e.pdf) for timer operation, peripheral pin selection and output compare.
- [Texas Instruments LM386 data sheet](https://www.ti.com/lit/ds/symlink/lm386.pdf) for amplifier wiring and power supply requirements.

## Shared work and documentation

The team combined EE 2361 techniques for GPIO, ADC, timers, interrupts, SPI, PPS and PWM on one PIC24. The [hardware guide](Hardware.md) lists the components, device references and connections. The [project guide](../README.md#build-and-play) explains how the foreground loop shares the board with the timer interrupts.

OpenAI Codex assisted with the example programs, test records, API tables and documentation layout. It reviewed formatting and revised source comments. The module guides adapt the team's [library manual](Library.pdf) to the submitted file layout.

## Diagrams

OpenAI Codex generated the [system architecture diagram](Appendices/System-Architecture.pdf) from the submitted firmware and checked its layout in draw.io. The timing plots use the nominal intervals defined in the firmware.

OpenAI Codex generated the [system schematic](Schematics/System-Schematic.png) and [wiring diagram](Schematics/System-Wiring.png) using Fritzing. The team supplied the component values, pin assignments and wiring details. Team members assembled the circuit and tested it on the physical board.
