# Space Duel 24

Space Duel 24 is a two-player arcade game running on the PIC24FJ64GA002. Each player uses a joystick to move within their half of the field and fires projectiles at the other player.

Each 30-second round starts after both joysticks calibrate. Player 1 controls the lower ship and player 2 controls the upper ship. Press down on the joystick shaft to fire using its built-in SW contact. There are no separate fire buttons. Each hit removes one of four hearts. A timeout or simultaneous elimination displays **PEACE** vertically in the center of the screen.

To play again, release both switches after the result appears. Then hold both switches. Play resumes once the result has been visible for one second and both switches are down. The presses can occur at different times.

[Library manual](docs/library/tex/Library.pdf) | [Hardware guide](docs/hardware/tex/Hardware.pdf) | [Hardware test results](Submission/Documentation/Appendices/Validation.pdf) | [Basic tests, examples and LaTeX](docs/library/README.md)

[Wiring diagrams](docs/resources.md#wiring-diagrams) · [Audio library](docs/audio/README.md) · [Build and test results](docs/testing.md#integrated-game-validation)

[Examples and flow](docs/interfaces.md) | [Release checks](docs/release.md) | [Authorship and sources](docs/contributions.md)

## 1. Project documents

Read these documents before adding or changing a module.

| Document | What it explains | When to use it |
| --- | --- | --- |
| [Software Library Reference](docs/api.md) | Program flow, public functions, inputs and return values. | When reusing a module or tracing an event. |
| [Audio Library](docs/audio/README.md) | Wiring, all public functions and two complete PIC24 examples. | When reusing the mixer or testing the speakers. |
| [Software Architecture](docs/architecture.md) | The purpose of each directory and file, the boundaries between modules, and the categories of interfaces they provide. | Before writing code or deciding where a function belongs. |
| [Hardware Resources](docs/resources.md) | Chip pins, peripheral assignments, timers, interrupts, and memory and timing budgets. | Before changing wiring, peripheral settings, or hardware resources. |
| [Testing](docs/testing.md) | Test steps, expected results, and the template for recording actual results. | Before integration and when preparing a pull request. |

Public function declarations belong in the corresponding `.h` files. Document parameter ranges, units, return values, and event behavior next to those declarations.

The [implementation notes](docs/api.md#implementation-and-sources) distinguish hardware work, software assistance and sources.

The application entry point is [main.c](code/app/main.c). [game.c](code/app/game.c) applies the match rules and [view.c](code/app/view.c) captures a consistent frame for the ST7796.

## 2. Repository structure

All paths below are relative to the repository root.

| Path | Contents |
| --- | --- |
| `code/app/` | Program entry point and game rules |
| `code/joystick/` | Joystick calibration, dead zone, sensitivity, and button debounce |
| `code/display/` | Game rendering, ST7796 operations, and graphics assets |
| `code/audio/` | Music, sound effects, and playback timing |
| `code/drivers/` | PIC24 ADC and SPI operations |
| `code/board/` | Pin definitions, clock, PPS, configuration bits, and shared time base |
| `SpaceDuel24.X/` | MPLAB X project and shared build settings |
| `docs/` | API reference, architecture, hardware assignments and test records |
| `hardware/` | System wiring diagrams and LTspice reference circuits |

Open the repository root in VS Code. Open `SpaceDuel24.X/` in MPLAB X.

## 3. Setup and team guides

All setup guides, team policies, and environment documentation are hosted directly on the [Project Wiki](https://github.com/humgzan/SpaceDuel24/wiki).

| Guide | Description | Online Wiki Link |
| --- | --- | --- |
| **Home** | Overview, reading order, and document hierarchy | [Wiki Home](https://github.com/humgzan/SpaceDuel24/wiki) |
| **Development Setup** | Git, identity, VS Code extensions, and repository cloning | [Development Setup](https://github.com/humgzan/SpaceDuel24/wiki/Development-Setup) |
| **Team Workflow** | Branching model, Conventional Commits, PRs, and review rules | [Team Workflow](https://github.com/humgzan/SpaceDuel24/wiki/Team-Workflow) |
| **Build and Program** | MPLAB X configuration, toolchains, build targets, and flashing | [Build and Program](https://github.com/humgzan/SpaceDuel24/wiki/Build-and-Program) |
| **FAQ** | Common development troubleshooting and hardware questions | [FAQ](https://github.com/humgzan/SpaceDuel24/wiki/FAQ) |

## 4. Quick start

1. Clone the whole repository.
2. Install XC16 v2.10 and Microchip PIC24F-GA-GB_DFP v1.11.479, which are selected by the current project.
3. Open the repository root in VS Code.
4. In MPLAB X, use **File → Open Project** and select `SpaceDuel24.X/`.
5. Select the default configuration and run **Clean and Build**. The production image is `SpaceDuel24.X/dist/default/production/SpaceDuel24.X.production.hex`.
6. For a board test, check the [pin map](docs/resources.md#1-chip-pin-allocation), select the connected programmer and use **Make and Program Device**. Keep both sticks centered with the switches released during startup.

The shared project targets the integrated game. The standalone audio and display examples have their own entry points and must be built separately. When adding or moving a source file, use a relative path and commit the shared MPLAB project configuration with the change.

## Maintaining the firmware

Generate the firmware reference with **doxygen Doxyfile.app**. Run **python tests/app/run.py** for the host regressions. Use [standalone targets](docs/interfaces.md#standalone-targets) when testing an individual device. See the [migration and hardware checklist](docs/refactor.md) before flashing this branch.
