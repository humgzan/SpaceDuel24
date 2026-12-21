# Space Duel 24 Audio Library

**EE 2361 · PIC24FJ64GA002 · C / XC16**

[Hardware](#hardware-and-setup) · [Public interface](#public-interface) · [Basic example](#basic-example) · [Advanced example](#advanced-example) · [Demos and recordings](examples.md)

The library mixes looping music, eight game effects and programmable sine tones on one PWM pin. Four voices (melody, bass and two effects) let both players fire while the music continues. Playback requests return immediately, so the game can read both joysticks and update the ST7796 display.

[Public header][header] · [Driver](../../code/audio/audio.c) · [Game integration](integration.md) · [System wiring][wiring] · [Full project API][api]

## Program flow

1. **Request a sound.** A 30-second round with battle music starts after calibration. The game polls the joysticks every 5 ms, even during display transfers, and advances at most once per 20 ms. Each accepted shot costs 25 energy and requests one sound.
2. **Mix four voices.** Every 80 µs, Timer3 advances four `Voice` records through `Segment` sequences of pitches, waveforms, durations and envelopes. Music gain falls in 3 ms during effects and recovers in 12 ms afterward. A soft limiter compresses peaks above 100 counts in magnitude, mapping 119 to 111.
3. **Drive the speakers.** The interrupt writes one duty code to `OC1RS`. Timer2 and OC1 hold it for five PWM cycles. Code 128 is silence. The filter and amplifier convert the signal into speaker voltage.
4. **End the round.** Four hits eliminate a ship. The game stops all voices and plays the result cue. A timeout or double knockout displays **PEACE**. Release both switches, wait one second after the result appears and press both to restart.

## Hardware and setup

| Part | Connection or setting |
| --- | --- |
| [Microchip PIC24FJ64GA002][pic], 28-pin SPDIP | 3.3 V, 16 MHz instruction clock. Map OC1 to RB7/RP7, pin 16. Reserve Timer2 for 62.5 kHz PWM and Timer3 for 12.5 kHz sampling. |
| Filter and input | Pin 16 → 5.1 kΩ → filter node. Connect 10 nF from this node to ground. Continue through 1 µF, then two parallel 100 kΩ resistors (50 kΩ) to LM386 pin 3. Connect 2.2 kΩ from pin 3 to ground. |
| [Texas Instruments LM386][amp] | Pin 6 to 5 V with 100 nF and 10 µF bypass capacitors to ground. Connect pins 2 and 4 to the PIC24 ground. Leave pins 1, 7 and 8 open. |
| Output and speakers | Connect the positive lead of a 220 µF capacitor to pin 5. Its negative lead feeds two parallel 8 Ω speakers (4 Ω nominal) returning to ground. Add a separate series branch from pin 5 through 10 Ω, 100 nF and 100 nF to ground. |

**Build either example.** Create a separate MPLAB X project for the PIC24FJ64GA002. Use XC16 2.10, add `code/` to the include path and compile one example as `main.c` with these files under [`code/`][source].

- `audio/audio.c`, `board/board.c` and `board/config_bits.c`
- `drivers/adc.c` and `joystick/joystick.c` for the shared board adapter. No display or joystick hardware is required.

**Porting.** On another compatible board, supply the clock and pin mapping, compile `audio.c` once and include `audio.h`. Only the advanced example reads the board’s 1 ms Timer1 tick. Keep interrupts enabled. Call the API from the foreground after successful initialization.

## Public interface

The [header][header] exports 11 device functions. Volume changes apply immediately. Values above 100 clamp to 100%.

| Function and arguments | Return value and behavior |
| --- | --- |
| `audio_init(uint32_t instruction_hz)` | `bool`. Returns `true` for `16000000UL`. Starts PWM and sampling, clears playback, unmutes and restores defaults. Otherwise returns `false` without changing state. |
| `audio_reset(void)` | `void`. Stops all voices and preserves volume and mute settings. |
| `audio_start_music(AudioTrack track)` | `void`. Starts or restarts `AUDIO_TRACK_BATTLE` in a loop. Ignores an invalid track. |
| `audio_stop_music(void)` | `void`. Stops melody and bass. Effects continue. |
| `audio_play_effect(AudioEffect effect)` | `bool`. Returns `true` if accepted. Returns `false` before initialization, for an invalid ID or when both slots have higher priority. |
| `audio_play_tone(uint16_t hz, uint16_t duration_ms)` | `bool`. Returns `true` for an accepted priority-4 sine tone (100–3000 Hz, 1–5000 ms). Returns `false` before initialization or outside either range. |
| `audio_set_master_volume(uint8_t percent)` | `void`. Scales all voices, 0–100%. Default 100%. |
| `audio_set_music_volume(uint8_t percent)` | `void`. Scales melody and bass, 0–100%. Default 100%. |
| `audio_set_effect_volume(uint8_t percent)` | `void`. Scales effects and tones, 0–100%. Default 50%. |
| `audio_set_mute(bool mute)` | `void`. `true` silences output while playback advances. `false` restores output. |
| `audio_is_playing(void)` | `bool`. Returns `true` while any voice is active, even when muted or set to zero volume. |

### Effect selection

The mixer takes a free slot first. When both are busy, a request of equal or higher priority replaces the lowest priority effect. Ties select the first slot. The driver never queues rejected requests.

| Priority | `AudioEffect` values |
| --- | --- |
| 4 (highest) | `AUDIO_TIMEOUT`, `AUDIO_VICTORY` |
| 3 | `AUDIO_START`, `AUDIO_EXPLOSION` |
| 2 | `AUDIO_HIT`, `AUDIO_COUNTDOWN` |
| 1 | `AUDIO_SHOT_P1`, `AUDIO_SHOT_P2` |

### Host tests only

Define `AUDIO_HOST_TEST` to expose `uint8_t audio_test_sample(void)`. Each call advances one 80 µs sample and returns the duty code (128 at silence). In a single-threaded test, `audio_init(16000000UL)` followed by `audio_test_sample()` should yield 128.

## Basic example

Listen for a one-second 440 Hz tone followed by silence. If silent throughout, check the 62.5 kHz carrier at pin 16, then the filtered signal and amplifier supply.

```c
#include "board/board.h"
#include "audio/audio.h"

int main(void)
{
    board_clock_init();
    if (!board_audio_pin_init() || !audio_init(BOARD_FCY_HZ))
        return 1;
    if (!audio_play_tone(440, 1000))
        return 2;

    for (;;) { /* Timer3 finishes the tone. */ }
}
```

## Advanced example

This sequence calls all 11 device functions and all eight effects. Each step runs once, 750 ms apart. Listen for a two-tone chord, the start cue, music under both shots, a brief mute and a final victory cue. A return of `1` indicates setup failure. A return of `2` indicates an unexpected playback result.

```c
#include "board/board.h"
#include "audio/audio.h"

static bool cue(unsigned step)
{
    switch (step) {
    case 0:  /* Both tones outrank the shot, so rejection is expected. */
        return audio_play_tone(440, 250)
            && audio_play_tone(660, 250)
            && !audio_play_effect(AUDIO_SHOT_P1);
    case 1:  return audio_play_effect(AUDIO_START);
    case 2:  audio_start_music(AUDIO_TRACK_BATTLE); break;
    case 3:  /* Both players fire while the music loops. */
        return audio_play_effect(AUDIO_SHOT_P1)
            && audio_play_effect(AUDIO_SHOT_P2);
    case 4:  return audio_play_effect(AUDIO_HIT);
    case 5:  /* The explosion replaces the first of two equal shots. */
        return audio_play_effect(AUDIO_SHOT_P1)
            && audio_play_effect(AUDIO_SHOT_P2)
            && audio_play_effect(AUDIO_EXPLOSION);
    case 6:  audio_set_mute(true); return audio_is_playing();
    case 7:  audio_set_mute(false); break;
    case 8:  return audio_play_effect(AUDIO_COUNTDOWN);
    case 9:  return audio_play_effect(AUDIO_TIMEOUT);
    case 10:
        audio_stop_music();
        return audio_play_effect(AUDIO_VICTORY);
    }
    return true;
}


int main(void)
{
    uint16_t last;
    unsigned step = 0;

    board_clock_init();
    if (!board_audio_pin_init() || !audio_init(BOARD_FCY_HZ))
        return 1;

    audio_set_master_volume(100);
    audio_set_music_volume(100);
    audio_set_effect_volume(50);
    last = board_millis();

    for (;;) {
        uint16_t now = board_millis();

        /* Unsigned subtraction handles the 16-bit tick rollover. */
        if (step < 11 && (uint16_t)(now - last) >= 750u) {
            last = now;
            if (!cue(step++))
                return 2;
        }
        if (step == 11 && !audio_is_playing()) {
            audio_reset();
            step = 12;  /* Stay idle after the last cue. */
        }
    }
}
```

## Verification

- **Software.** Both examples compile and link with XC16 2.10 at `-O1`. Host tests check the tone duration, slot priorities, mute, timer rollover and return to silence. See the [test record][tests], [mixer tests][host] and [reproduction steps](examples.md#test-the-current-mixer).
- **Circuit.** The 9.5 s LTspice model predicts 0.317 V RMS and 25.12 mW total across 4 Ω. Earlier board tests confirmed playback. The final mix still needs listening, clipping and Timer3 runtime checks under full display load. Each interrupt must finish within 80 µs. See [bench checks](integration.md#bench-checks).

## Individual contribution and AI assistance

- **Hardware and design.** Speaker circuit assembly, playback tests, timer selection and volume tuning. The project added automatic music gain control and soft limiting to the [earlier mixer][prior].
- **Independently written code.** [Team confirmation pending](../api.md#implementation-and-sources).
- **AI assistance.** OpenAI Codex assisted with the synthesizer, tests, joystick processing, game integration, simulation analysis, figures and documentation.

[source]: ../../code/
[header]: ../../code/audio/audio.h
[wiring]: ../resources.md#wiring-diagrams
[api]: ../api.md
[pic]: https://ww1.microchip.com/downloads/en/DeviceDoc/39881e.pdf
[amp]: https://www.ti.com/lit/ds/symlink/lm386.pdf
[tests]: ../testing.md#integrated-game-validation
[host]: ../../tests/audio/test.c
[prior]: https://github.com/humgzan/SpaceDuel24/blob/0366b9671e535696d9e9c59920893ad48ba44206/code/audio/audio.c
