# Implementation and source record

## 1. Code written independently by team members

**Team confirmation pending.** No function has been independently verified as wholly student-written in this record. For each such contribution, identify the author, file and function, original revision and the behavior they implemented. Distinguish later AI edits from the original work. A Git author, code owner or presenter alone does not establish authorship.

Jason is responsible for explaining and maintaining the application. The team reports hardware play on Xu's integration branch. Hardware work, design choices and testing are separate contributions from independently written source code.

## 2. AI-assisted implementation

| Evidence | Contribution and boundaries |
|---|---|
| [Initial app](https://github.com/humgzan/SpaceDuel24/commit/fdf5bee4833683a4e8251653b04545c49c21824d) | Jason specified match behavior. OpenAI Codex assisted with the C implementation of the fixed projectile pool, per-pixel collision passes, energy, timeouts and foreground input. |
| [Xu's integration](https://github.com/humgzan/SpaceDuel24/commit/5f2848288c9e568366077de55b77cd87a36b4e8d) | Xu contributed integration of the view, audio events and rematch logic. The main source declares AI assistance. Confirm original function-level authorship with Xu. |
| [Input](../code/joystick/joystick.h) and [audio](audio/README.md) | Source notes identify AI assistance for controller processing, ADC, board adapter, synthesis and tests. See the audio manual for earlier mixer and hardware details. |
| [Combined app](https://github.com/humgzan/SpaceDuel24/commit/80cacf1e683767e6685fcbc8cdfb9ec9b339729f) and release cleanup | OpenAI Codex helped reconcile the foreground callback with the display driver, remove duplicate spark timing, format app sources, write examples, tests and documentation. These changes do not transfer authorship of earlier components. |

## Prior work and resources

- [Chen's renderer](https://github.com/humgzan/SpaceDuel24/pull/10) and [rotated PEACE fix](https://github.com/humgzan/SpaceDuel24/pull/12) supply panel rendering, effects and letter spacing. The app adds snapshot conversion and game event timing. Confirm the origins of the panel initialization sequence, fonts, sprite art and any AI assistance with Chen.
- [Integrated project](https://github.com/humgzan/SpaceDuel24/pull/13) supplies the wiring illustrations, audio examples and shared reference. See [device references](api.md#implementation-and-sources).
- Before submission, list any outside projects, libraries, artwork and music consulted, links, quoted or adapted sections, and what the team changed. Record the group's prior-work search and actual results. Confirm each member's AI tools and boundaries. If the independent component remains unclear, consult the teaching team before submitting.

### Firmware organization update

OpenAI Codex assisted Jason with macro naming, Doxygen comments across modules, pin and timer consolidation, example migration and project file changes. Chen's TFT configuration moved into board.c and pinmap.h. SPI and LCD filenames changed while the original entry points and contributor history remain traceable in the earlier commits.

### Documentation and supplementary examples

OpenAI Codex assisted with the three LaTeX manuals, API call-site mapping, diagnostic and input replay examples, image integrity checker and run records. Jason Zhang supplied the component list, physical test results for checks 00 through 09, manual stopwatch reading, photographs, MPLAB output and demonstration video. Codex helped organize that evidence, index the recording and typeset the results. The team performed the hardware tests.

OpenAI Codex assisted with the standalone tone entry point, host return path for the panel example, tests/basic harnesses, build script and example documentation. Jason confirmed that the final controls use the two built-in joystick SW contacts. Jason ran two Windows desktop builds with XC16. Codex compared the ELF files, adapted the batch script for the repository and recorded the results. The basic examples passed host tests and PIC24 linking. Jason also ran the XC16 diagnostic build. Codex assisted with the diagnostic launcher, host verification, static API index and validation report. No standalone board tests are claimed.
