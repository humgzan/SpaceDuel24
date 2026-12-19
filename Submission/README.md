# Space Duel 24

**EE 2361 · Fall 2026** · Two players steer with joysticks and press the sticks to fire. One PIC24FJ64GA002 runs the game, display and audio. Four hits win a round. A timeout or simultaneous knockout ends in a draw.

[Library manual (PDF)](Documentation/Library.pdf) · [System architecture (PDF)](Documentation/Appendices/System-Architecture.pdf) · [Hardware and wiring](Documentation/Hardware.md) · [Contributions and AI use](Documentation/Contributions.md)

[Demo video](Demo/SpaceDuel24-Demo.mp4) · [Presentation (PPTX)](Presentation/SpaceDuel24-Presentation.pptx) · [Slides (PDF)](Presentation/SpaceDuel24-Presentation.pdf)

## Team

| Member | Responsibility | Library guide |
| --- | --- | --- |
| Jason Zhang | Game rules, collision detection and hardware testing | [Game.md](Documentation/Game.md) |
| Siqi Chen | TFT driver, graphics and rendering | [Display.md](Documentation/Display.md) |
| Puze Han | Joystick calibration, input processing and fire switches | [Joystick.md](Documentation/Joystick.md) |
| Justin Xu | Audio synthesis, playback and initial system integration | [Audio.md](Documentation/Audio.md) |

The manual and the four module guides cover the same 63 public functions. [Game.md](Documentation/Game.md#board-api) includes the board API. The joystick guide covers ADC1, and the display guide covers SPI1.

## Final ZIP layout

<details>
<summary>File map and purpose of each file</summary>

```text
Submission/
├── README.md                           Project and build guide
├── Source/
│   ├── code/                           Game firmware
│   │   ├── app/
│   │   │   ├── main.c                  Startup, input polling and sound events
│   │   │   ├── game.c, game.h          Match state, movement and collisions
│   │   │   └── view.c, view.h          Frame snapshots and result timing
│   │   ├── board/
│   │   │   ├── board.c, board.h        Clock, pin routing and input sampling
│   │   │   ├── config_bits.c           Oscillator and programmer settings
│   │   │   └── pinmap.h                Physical pins and peripheral assignments
│   │   ├── drivers/
│   │   │   ├── adc.c, adc.h            Analog stick readings
│   │   │   └── spi.c, spi.h            Display transfers and timeout handling
│   │   ├── joystick/
│   │   │   └── joystick.c, joystick.h  Axis scaling and button debounce
│   │   ├── display/
│   │   │   ├── st7796.c, st7796.h      Panel commands and pixel transfers
│   │   │   ├── renderer.c, renderer.h  Scene updates, scores and effects
│   │   │   └── graphics_assets.h       Colors, ships and lettering
│   │   └── audio/
│   │       └── audio.c, audio.h        Music, effects and PWM output
│   └── examples/                       Separate programs for testing the APIs
│       ├── audio_example.h             Standalone audio clock and pin setup
│       ├── basic/
│       │   ├── audio_tone.c            Play 440 Hz for one second
│       │   ├── panel_check.c           Draw a red square on white
│       │   └── joystick_check.c        Inspect both sticks and press events
│       └── advanced/
│           ├── audio_demo.c            Test mixing, priorities, mute and reset
│           ├── diagnostics.c           Exercise the bus, controls and graphics
│           └── input_trace.c           Replay button bounce on a host computer
├── Documentation/
│   ├── Library.pdf                     API reference and usage examples
│   ├── Game.md, Display.md             Game, board and display APIs
│   ├── Joystick.md, Audio.md           Input and sound API guides
│   ├── Hardware.md                     Parts, data sheets, wiring and setup
│   ├── Contributions.md                Individual work, prior work and AI use
│   ├── Schematics/
│   │   ├── System-Schematic.png        Circuit connections
│   │   └── System-Wiring.png           Physical wiring reference
│   ├── Photos/
│   │   ├── System-Assembly.jpg         Complete prototype
│   │   ├── Controller-Board.jpg        PIC24 and programmer
│   │   ├── Audio-Circuit.jpg           Amplifier and speakers
│   │   ├── Multiplayer-Test.jpg        Two-player controls
│   │   ├── Active-Gameplay.jpg         Gameplay and status display
│   │   ├── Player-1-Victory.jpg        Player 1 wins
│   │   ├── Player-2-Victory.jpg        Player 2 wins
│   │   └── Timeout-Result.jpg          Draw at the time limit
│   └── Appendices/
│       ├── Audio-Subsystem.pdf         Audio signal path
│       ├── System-Architecture.pdf     Program flow and timing
│       └── Validation.pdf              Recorded build and hardware tests
├── Presentation/
│   ├── SpaceDuel24-Presentation.pptx   Original demo slides
│   └── SpaceDuel24-Presentation.pdf    Printable slides
└── Demo/
    └── SpaceDuel24-Demo.mp4            Recorded two-player demonstration
```

</details>

## Build and play

1. Create a standalone PIC24FJ64GA002 project in MPLAB X 6.35 with XC16 2.10, device pack PIC24F-GA-GB 1.11.479 and optimization `-O1`.
2. Add all `.c` files under `Source/code/` in place. Keep the header directories intact. Build each example separately so the game has only one `main()`.
3. Check the [wiring diagram](Documentation/Schematics/System-Wiring.png), program the board with MPLAB Snap and center both sticks during calibration.
4. Move each stick to steer and press it to fire. To restart, release both switches on the result screen, then hold both down. The result stays visible for at least one second.

The game targets 5 ms between input polls, 20 ms between movement steps and 40 ms between frames. The LCD callback can service input and game logic during transfers. Timer3 mixes one audio sample every 80 µs.
