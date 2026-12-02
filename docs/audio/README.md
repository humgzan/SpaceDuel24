# SpaceDuel24 audio

The PIC24 audio driver mixes looping music and two concurrent effects. Timer3 updates the mixer at 12.5 kHz. Timer2 and OC1 drive 62.5 kHz PWM on RB7/RP7. Master, music and effect defaults are **90%, 90%, and 50%**.

## Try the demo

- [Digital WAV](media/Digital_Demo.wav) from the C mixer, with fixed playback gain of 0.70.
- [Simulated analog WAV](media/Analog_Demo.wav) from the modeled 4 ohm parallel speaker pair, at 1.5 V per full scale.

![Digital and simulated analog comparison](media/01_showcase_comparison.png)

Both WAVs cover the same 9.5-second sequence. The analog export uses a simplified LM386 approximation and is useful for comparing waveforms and hearing the sequence through the modeled circuit. Speaker acoustics, physical clipping, and supply current require bench measurements.

See [integration.md](integration.md) for the API, hardware wiring and bench checks. The editable [LTspice schematic](../../hardware/audio/ltspice/Audio_Simulation.asc) shows the filter, amplifier and speaker load.

Two 100 kOhm resistors in parallel form R2 (50 kOhm). Two identical 8 ohm speakers in parallel present a nominal 4 ohm load. Load power is the total for the pair; each identical modeled branch receives half. Solo music uses a 250/128 trim (about +5.8 dB); with active effects the trim ramps toward 104/128.

![LTspice audio simulation schematic](media/circuit-schematic.png)

The PWM stimulus, two resistive speaker equivalents and RLEAK are simulation elements. Use the wiring notes for the physical circuit.

## Test and regenerate

Build `examples/audio/audio_demo.c` alone in a PIC24FJ64GA002 XC16 project using `-O1`. It initializes its own clock and PPS and has its own main.

For a host test, from the repository root in PowerShell:

```powershell
New-Item -ItemType Directory -Force ../local-audio/build | Out-Null
gcc -std=c99 -O2 -Wall -Wextra -Werror -DAUDIO_HOST_TEST code/audio/audio.c tests/audio/test.c -o ../local-audio/build/audio-test.exe
../local-audio/build/audio-test.exe
```

With GCC, Python and LTspice installed:

```powershell
python -m venv ../local-audio/.venv
../local-audio/.venv/Scripts/python.exe -m pip install -r tools/audio/requirements.txt
./tools/audio/Run_Audio.ps1
```

The one-command run generates the showcase from the C mixer, simulates the average PWM duty across the sequence and runs a short switching simulation. Intermediate files go to `../local-audio/runs/averaged`. Report export writes two WAVs and five figures to `../Report`. For digital-only preview use `run_audio.py --digital-only` with the same Python environment.
