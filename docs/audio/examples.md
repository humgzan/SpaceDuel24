# Audio demos and recordings

For a one-second speaker check and a complete API demonstration, build the [basic](README.md#basic-example) or [advanced](README.md#advanced-example) program in the library manual.

## Examples and recordings

| Asset | What it demonstrates |
| --- | --- |
| [Standalone demo](../../examples/audio/audio_demo.c) | An 8.35 s loop with three test tones, music and effects at the game defaults. Build it separately because it defines its own clock, pins and `main`. |
| [Digital WAV](media/Digital_Demo.wav) and [analog WAV](media/Analog_Demo.wav) | The same 9.5 s sequence before and after the simulated filter and LM386. The [waveforms](media/01_showcase_comparison.png) show individual effects, music and overlapping sounds. |
| [LTspice source](../../hardware/audio/ltspice/Audio_Simulation.asc) and [circuit preview](media/circuit-schematic.png) | Compare the filter, LM386 and parallel loads with the [physical wiring](README.md#hardware-and-setup). |

The digital WAV uses a gain of 0.70. The analog WAV uses 1.5 V per full scale. Compare event timing by ear. Use the [simulation results](../testing.md#integrated-game-validation) for electrical levels and measure loudness on the assembled board.

## Test the current mixer

Run from the repository root in PowerShell with GCC on the path.

```powershell
$test = Join-Path $env:TEMP 'sd24-audio-test.exe'
gcc -std=c99 -O2 -Wall -Wextra -Werror -DAUDIO_HOST_TEST code/audio/audio.c tests/audio/test.c -o $test
if ($LASTEXITCODE -eq 0) { & $test }
```

After a driver change, run `python tests/audio/generate_demo.py` to refresh the standalone source. Compile that file alone in a separate XC16 project for the PIC24FJ64GA002. Run `python tests/audio/render_wav.py` to save the loop as `../local-audio/audio_demo_8.35s.wav`.

To reproduce the 9.5 s comparison, use the [archived workflow](https://github.com/humgzan/SpaceDuel24/blob/adbe27ffaaf9e0173c620b6f22fca3ccfdd5fe77/docs/audio/examples.md#test-the-current-mixer) with its [matching sources](https://github.com/humgzan/SpaceDuel24/tree/adbe27ffaaf9e0173c620b6f22fca3ccfdd5fe77). The audio development branch also retains the [LTspice tools](https://github.com/humgzan/SpaceDuel24/tree/xu/audio/tools/audio).
