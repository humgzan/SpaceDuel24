# Space Duel 24 Audio Library

The PIC24FJ64GA002 mixes a looping melody, bass and two sound effects on one PWM pin. Playback runs in the background while the application reads inputs and updates the display.

[Audio subsystem overview (PDF)](Appendices/Audio-Subsystem.pdf) · [System schematic](Schematics/System-Schematic.png) · [Wiring diagram](Schematics/System-Wiring.png)

## Hardware

| Device | Part and reference | Connection |
| --- | --- | --- |
| Controller | Microchip [PIC24FJ64GA002](https://ww1.microchip.com/downloads/en/DeviceDoc/39881e.pdf), 28-pin SPDIP | 3.3 V. Map OC1 to RB7/RP7, pin 16. |
| Amplifier | Texas Instruments [LM386N](https://www.ti.com/lit/ds/symlink/lm386.pdf) | 5 V on pin 6. Connect pins 2 and 4 to the controller ground. |
| Two speakers | EE 2361 kit `ELSPKR80HM23MMPCPIN01`, 23 mm, PCB-pin | Two 8 Ω speakers in parallel give a nominal 4 Ω load. |

Filter PWM with 5.1 kΩ and 10 nF. Feed pin 3 through the coupling capacitor and divider shown in the schematic. Connect pin 5 to the speakers through 220 µF, positive lead toward pin 5.

## Setup and reuse

- **Build** — In MPLAB X, select PIC24FJ64GA002 and XC16 2.10 at `-O1`. Compile [audio.c](../Source/code/audio/audio.c) with one example. Keep the supplied folder layout.
- **Examples** — [audio_example.h](../Source/examples/audio_example.h) sets the clock, routes OC1 and calls `audio_init()`. Its `audio_example_init()` helper returns false if routing or initialization fails.
- **Other applications** — Include [audio.h](../Source/code/audio/audio.h). Configure the 16 MHz instruction clock and route OC1 to a compatible output before initialization. Call the API from foreground code only.
- **Resources** — Reserve Timer2, Timer3 and OC1. Allow priority 3 interrupts. Four voices use 88 bytes of static RAM.

## Program flow

1. Initialize the mixer, then start music or request one sound per event. Calls return immediately.
2. Timer3 mixes four voices every 80 µs. Music gain falls during effects and recovers afterward. A soft limiter compresses peaks beyond ±100 counts.
3. Timer2 and OC1 repeat each sample for five PWM cycles at 62.5 kHz. Silence is code 128 (50% duty).

## Public API

All arguments are inputs. Volume settings are capped at 100%.

| C signature | Purpose | Input | Result |
| --- | --- | --- | --- |
| `bool audio_init(uint32_t instruction_hz);` | Start or restart | Clock in Hz | True at 16000000 Hz. Clears playback and mute, restores defaults. Other values return false with no change. |
| `void audio_reset(void);` | Stop playback | None | Clears all voices. Keeps volume and mute settings. |
| `void audio_start_music(AudioTrack track);` | Start or restart music | `AUDIO_TRACK_BATTLE` | Loops melody and bass. Ignores unknown IDs. |
| `void audio_stop_music(void);` | Stop music | None | Effects continue. |
| `bool audio_play_effect(AudioEffect effect);` | Play once | Effect ID below | True if started. False before setup, for invalid IDs or if both slots outrank the request. |
| `bool audio_play_tone(uint16_t hz, uint16_t duration_ms);` | Play a sine tone | 100–3000 Hz, 1–5000 ms | True on start at priority 4. False before setup or outside either range. |
| `void audio_set_master_volume(uint8_t percent);` | Overall gain | 0–100%, default 100% | Scales both groups. |
| `void audio_set_music_volume(uint8_t percent);` | Music gain | 0–100%, default 100% | Scales melody and bass. |
| `void audio_set_effect_volume(uint8_t percent);` | Effect gain | 0–100%, default 50% | Scales effects and tones. |
| `void audio_set_mute(bool mute);` | Mute or restore | True to mute | Playback time advances. False restores output. |
| `bool audio_is_playing(void);` | Check activity | None | True if any voice is active, even during mute or a rest. |
| `uint8_t audio_test_sample(void);` | Host only | None | Advances one sample and returns its 8-bit duty code. Requires `AUDIO_HOST_TEST`. |

### Effect priorities

| Priority | Effect IDs |
| --- | --- |
| 1 | `AUDIO_SHOT_P1`, `AUDIO_SHOT_P2` |
| 2 | `AUDIO_HIT`, `AUDIO_COUNTDOWN` |
| 3 | `AUDIO_EXPLOSION`, `AUDIO_START` |
| 4 | `AUDIO_TIMEOUT`, `AUDIO_VICTORY` |

The mixer uses a free slot first. When both slots are busy, equal or higher priority can replace the weakest effect. Slot A loses a tie. Rejected sounds are never queued.

## Basic usage

Build [audio_tone.c](../Source/examples/basic/audio_tone.c) with the driver. Only the controller and audio circuit are needed. Program the board and let `main()` run without breakpoints.

```c
#include "../audio_example.h"

volatile bool tone_started;

int main(void)
{
    tone_started = audio_example_init() && audio_play_tone(440u, 1000u);
    for (;;) {
        /* Timer3 handles playback. */
    }
}
```

Expect one second of 440 Hz audio followed by silence. Reset to repeat. If `tone_started` is false, check setup. If true but silent, check pin 16 and the amplifier supply.

## Advanced usage

Replace the basic entry point with [audio_demo.c](../Source/examples/advanced/audio_demo.c). Build and run once. The demo waits 750 ms between cues.

| Feature | Call site | Action | Expected result |
| --- | --- | --- | --- |
| Setup and gain | `main()`, `play_sequence()` | Initialize and set master, music and effects | Levels start at 100%, 100% and 50%. |
| Priority | `play_sequence()` | Play 440 and 660 Hz tones, then request a shot | Both tones play. The shot is rejected. |
| Mixing | `play_cue()`, `fire_both()` | Play the start cue, music, both shots and a hit | Music continues under the effects. |
| Replacement | `play_sequence()` | Fire both shots again, then request an explosion | The explosion replaces the first shot. |
| Mute and status | `play_sequence()` | Mute for one interval, restore and check playback | Music remains active. |
| Stop and reset | `play_sequence()`, `main()` | Play countdown and timeout, stop music, play victory and reset | Victory plays alone. All voices finish idle. |
| Host sampling | `wait_for_cue()` | Advance 9,375 samples per interval | The sequence runs without hardware timers. |

After playback, inspect `demo_status` for success (0), setup failure (1) or an unexpected playback result (2).

### Host check and limits

Run from `Source/` with GCC. The exit code matches `demo_status`.

```sh
gcc -std=c99 -O2 -DAUDIO_HOST_TEST code/audio/audio.c examples/advanced/audio_demo.c -o audio_demo
./audio_demo
```

Both examples link with XC16. The host check tests playback logic. The [board video](../Demo/SpaceDuel24-Demo.mp4) shows the integrated game. The mixer must finish within 80 µs. Measure interrupt time and speaker output on the board.
