# Hardware validation, 17 December 2026

[Completed hardware test record](../../Submission/Documentation/Appendices/Validation.pdf) | [LaTeX source](tex/Validation.tex)

## Production build 628f40f

| Check | Result | Evidence |
|---|---|---|
| Tracked production sources in two local builds | Match | No diff under code/ against 628f40f. MPLAB generated project settings differed. |
| Image integrity | Pass | Both production HEX files were identical. All 1,894 Intel HEX record checksums and EOF checked. |
| Program bytes | 18,642 / 65,274 (28.56%) | MPLAB memoryfile.xml |
| Static data bytes | 1,516 / 8,192 (18.51%) | MPLAB memoryfile.xml. Remaining 6,676 bytes are not a measured stack margin. |
| Programmer | Pass | [MPLAB output](media/build-extract.txt) shows three completed programming and verification operations with Snap. |
| Flash and startup | Pass, reported by Jason Zhang | The original project was programmed and entered two-player gameplay. |
| Functional checks 00-09 | 10 passed | Jason Zhang, December 17. See page 3 and the observations below. |

Build paths in the linker map identify XC16 2.10, MPLAB X 6.35 and PIC24F-GA-GB DFP 1.11.479. The image hash establishes file identity only. No new compilation in the automation environment was possible because Windows returned error 623 before XC16 started. Do not reuse these measurements for a changed firmware image.

Run `python docs/validation/check_build.py` from the root of a built checkout containing the baseline commit. This checks the tracked production code, Intel HEX checksums, expected hash and memory totals. It never opens the programmer.

## Additional software checks

The [basic example suite](../library/README.md#basic-examples) passed all three host tests with GCC 9.5.0. See page 7 of Validation.pdf for the checks and limitations. Two Windows desktop runs of XC16 2.10 compiled and linked all three targets from 2396601. The corresponding ELF files matched byte for byte. See the [linker output and SHA-256 values](media/xc16-basic.txt). These standalone images were not flashed.

The 14 host cases in tests/app/run.py and the supplemental input trace passed. The [peripheral diagnostic](media/xc16-advanced.txt) linked with XC16 2.10 using 19,959 program bytes and 1,034 data bytes. It was not flashed. See pages 8-10 for advanced verification and the [63-function call-site matrix](coverage.md).

## Functional observations

| ID | Check | Team observation |
|---|---|---|
| 00 | Program and start | Entered two-player gameplay. |
| 01 | Center both sticks | Ships appeared and music started after centering. No drift observed. |
| 02 | Move both players | Each ship remained in its assigned half. |
| 03 | Hold and tap | One shot per press. Repeated taps consumed energy and energy recovered. |
| 04 | Opposing shots | Both disappeared with a spark and left no visible residue. |
| 05 | Four P1 hits | [P1 won](../../Submission/Documentation/Photos/Player-1-Victory.jpg). |
| 06 | Four P2 hits | [P2 won](../../Submission/Documentation/Photos/Player-2-Victory.jpg). |
| 07 | Timed draw | [PEACE](../../Submission/Documentation/Photos/Timeout-Result.jpg) after approximately 30.38 s by hand. |
| 08 | Restart | Holding both switches on the result screen started a fresh round without a stray shot. |
| 09 | [Joint play](../../Submission/Documentation/Photos/Multiplayer-Test.jpg) | Music and effects continued during movement, shots and [display updates](../../Submission/Documentation/Photos/Active-Gameplay.jpg). |

The firmware checks for both switches released once on the result screen, then both held at least one second after the result appeared. The players can press at different times. The single stopwatch observation was about 0.38 s above the target. It does not measure clock error.

The [hardware guide](../hardware/tex/Hardware.pdf) shows the assembly. Page 6 of the validation report indexes the separate demo.mp4 recording. The [MPLAB screenshot](media/build.png) accompanies the log excerpt.
