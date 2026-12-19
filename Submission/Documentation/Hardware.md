# Space Duel 24 hardware

[System schematic](Schematics/System-Schematic.png) · [Wiring diagram](Schematics/System-Wiring.png) · [Controller board](Photos/Controller-Board.jpg) · [Audio circuit](Photos/Audio-Circuit.jpg)

![Assembled prototype with two joysticks, a TFT, the PIC24 board and two speakers](Photos/System-Assembly.jpg)

## Prototype parts

| Part | Qty | Model and use |
| --- | ---: | --- |
| Controller | 1 | Microchip [PIC24FJ64GA002](https://ww1.microchip.com/downloads/en/DeviceDoc/39881e.pdf), 28-pin SPDIP |
| Display | 1 | [Hosyond B0CKRJ81B5](https://www.amazon.com/dp/B0CKRJ81B5), 4-inch SPI TFT with a [Sitronix ST7796S](https://www.lcdwiki.com/res/MSP4021/ST7796S-Sitronix.pdf) controller, 320 × 480 in portrait mode |
| Joystick | 2 | [DIYables DIY-DIY-JOYSTICK-V2-2](https://diyables.io/products/joystick), two analog axes and a built-in fire switch per player |
| Amplifier | 1 | Texas Instruments [LM386N](https://www.ti.com/lit/ds/symlink/lm386.pdf), 5 V supply |
| Speaker | 2 | EE 2361 kit `ELSPKR80HM23MMPCPIN01`, 8 Ω each, 23 mm, PCB pins |
| Programmer | 1 | MPLAB Snap on the PGx1 programming pair |

## PIC24 connections

Pin numbers refer to the 28-pin package viewed from above. Signals in each row follow the pin order.

| Pins | PIC24 signals | Connection |
| --- | --- | --- |
| 1, 4, 5 | MCLR, PGED1, PGEC1 | Snap reset, data and clock |
| 2, 3, 11 | AN0, AN1, RB4 | Player 1 X, Y and SW |
| 6, 7, 12 | AN4, AN5, RA4 | Player 2 X, Y and SW |
| 8, 27 | VSS | Common ground |
| 13, 28 | VDD | 3.3 V |
| 16 | RB7/RP7 | OC1 PWM to the audio filter |
| 17, 18 | RP8, RP9 | SPI1 clock and MOSI to the TFT |
| 19, 20 | DISVREG, VCAP | Ground pin 19. Connect 10 µF from pin 20 to ground. |
| 21, 22, 23 | RB10, RB11, RB12 | TFT chip select, data/command and reset |

## Setup and operation

1. With power off, check the common ground. Connect both joysticks and the TFT VCC and LED/BL pins to 3.3 V. Give each SW input its own 10 kΩ pull-up to 3.3 V. Pressing the stick grounds that input.
2. Connect LM386N pins 2 and 4 to ground and pin 6 to 5 V. The [audio circuit](Audio.md#hardware) uses two parallel 100 kΩ resistors at the input and two parallel speakers after the 220 µF output capacitor.
3. Power the board and program it with Snap. Leave both sticks centered during calibration. The ships appear and music starts when both controls are ready.
4. The game polls the controls every 5 ms and updates movement and collisions at 20 ms intervals. The mixer receives sound events while the renderer draws the current game state.

At a nominal 16 MHz instruction clock, Timer1 supplies the 1 ms time base. Timer3 mixes one sample every 80 µs. Timer2 and OC1 output each sample for five PWM cycles at 62.5 kHz.

## Hardware verification

Jason Zhang tested the assembled system on December 17, 2026. The integrated game passed all ten checks, including startup, joystick calibration, movement, firing, collisions and restart.

During the [two-player test](Photos/Multiplayer-Test.jpg), the [display](Photos/Active-Gameplay.jpg) kept updating while both players moved and fired. Music and effects remained audible. Four unblocked hits gave [player 1](Photos/Player-1-Victory.jpg) or [player 2](Photos/Player-2-Victory.jpg) a win. With both ships still alive, [PEACE](Photos/Timeout-Result.jpg) appeared after about 30.38 s in one hand-timed round.

The [test report](Appendices/Validation.pdf) covers the board tests on pages 3–5 and software checks on pages 7–10. Only the integrated game was tested on the board. The [demo video](../Demo/SpaceDuel24-Demo.mp4) shows the integrated game.

Jason Zhang supplied the parts list, test results, photos and video. OpenAI Codex helped organize this hardware summary.
