# Audio integration and bench notes

## Proposed resource change
Main's resources.md reserves RB7/RP7 (pin 16), OC1 and Timer2 for audio. PR #3 uses RA0/RA1/RB2/RB3/RB4/RA4 and ADC1, not audio resources. PR #2 retains OC1/Timer2 ownership. Request team agreement to reserve Timer3 (previously spare), enable its interrupt at priority 3 (below Timer1 priority 4), and change Timer2 to fixed carrier. Timer1 (shared 1 ms), ADC1 and SPI1 remain unchanged. Add the proposed changes to resources.md after team agreement. Board owns clock, GPIO and PPS. Avoid editing board.c independently of PR #3.

At FCY=16 MHz, T2 prescaler 1:1, PR2=255 gives 62.5 kHz PWM. T3 prescaler 1:1, PR3=1279 gives 12.5 kHz sample rate, 80 us budget. OC1RS is updated once per sample. Silence is code 128 (50% duty). Four voices: looping melody and harmony, plus two independently allocated effects. Higher priority steals lower; ties replace voice 1 if both priorities equal. No queue. Music does not stop during an effect. A fixed test tone uses an effect voice at highest priority. No external storage. Check const placement and map file; standalone static data measured at 120 bytes in the prior XC16 build. Runtime stack and ISR cost must be measured. If T3IF is already set again on ISR exit, the sampling deadline has been missed. To measure ISR runtime, temporarily toggle a team-approved spare pin at entry/exit using LAT; remove instrumentation for final integration.

## Existing analog circuit (user wired; earlier three-tone test produced sound)
The user reports audible output from the prior three-tone program, with an abnormal-sounding first tone. The exact speaker response and rated power are not verified. No hardware change is required for this test.

```
RB7 -- R1 5.1k --+-- C2 1uF -- R2 50k (2 x 100k parallel) --+-- LM386 pin 3
                 |                       |
               C1 10nF                  R3 2.2k
                 |                       |
                GND                     GND
LM386 pin 2,4 -> GND; pin 6 -> USB 5V; pins 1,7,8 open
Pin 5 -> C3 +220uF- -> both speaker + terminals; both speaker - terminals -> GND
Pin 5 -> R4 10 ohm -> C4 (100nF + 100nF in series) -> GND
Pin 6 -> C5 100nF and C6 10uF in parallel -> GND
PIC24 3.3V and LM386 5V remain separate; grounds are common.
```
Two 100 kOhm resistors in parallel form R2 (50 kOhm). Two identical 8 ohm speakers in parallel present a nominal 4 ohm load. Load power is the total for the pair; each identical modeled branch receives half. Solo music has +5.8 dB trim; active effects briefly lower the music trim while preserving the effects gain.

The first-order input RC filter has an unloaded corner of about 3.1 kHz. The speaker response is not measured; game effects emphasize midrange and higher frequencies. Keep the initial volume moderate; overlapping voices can saturate the digital mixer at high settings; master/group gain is applied before final clipping. Increase volume gradually and check for analog clipping or speaker overload. References: https://www.ti.com/lit/ds/symlink/lm386.pdf ; https://ww1.microchip.com/downloads/en/DeviceDoc/39881e.pdf ; https://ww1.microchip.com/downloads/en/DeviceDoc/39704a.pdf .

## Public API
All calls foreground-only. Initialize before other calls. No API allocates memory or waits for playback. Each call changing playback briefly masks the Timer3 interrupt. `audio_init(hz)` starts carrier and sampler, returns false unless hz=16000000; actual clock must be measured. `audio_reset()` clears music/effects, preserves volume/mute. `audio_start_music(track)` starts from beginning, ignores unknown track. `audio_stop_music()` stops music only. `audio_play_effect(effect)` returns true when allocated, false for invalid/rejected events. `audio_play_tone(hz,ms)` accepts 100..3000 Hz, 1..5000 ms, returns allocation success. `audio_set_master_volume`, `audio_set_music_volume`, `audio_set_effect_volume` take 0..100 percent, clamp >100. `audio_set_mute(bool)` keeps time advancing. `audio_is_playing()` reports active voices even if muted. The former no-op `audio_update(now_ms)` is removed; sampling is interrupt-driven.

Basic: after board init, `audio_init(16000000UL); audio_play_tone(440,1000);`.
Advanced: after successful board and audio init, `audio_set_master_volume(AUDIO_DEFAULT_MASTER_VOLUME); audio_set_music_volume(AUDIO_DEFAULT_MUSIC_VOLUME); audio_set_effect_volume(AUDIO_DEFAULT_EFFECT_VOLUME); audio_start_music(AUDIO_TRACK_BATTLE);` call `audio_play_effect(AUDIO_SHOT_P1)` or other enums once per accepted game event. On timeout or victory, stop music, request appropriate effect once. On new match call reset, then start music. No required delay or periodic foreground call. See examples/audio/audio_demo.c for full event sequence (sample-indexed demo-only scheduling). Game events and audio enum remain separate; adapt them in main.c, not audio.c.

## Test checklist
- AUDIO-01: scope PWM carrier; after RC filter measure 440, 880 and 1320 Hz, each 500 ms. Suggested initial tolerance ±2%, subject to clock accuracy. Compare silence and audio envelope.
- AUDIO-02: with full game, music and shots must not stall joystick or render. Measure sample ISR worst-case with all voices active, target comfortably below 80 us (prefer <40 us). Check Timer1 tick accuracy; inspect missed samples.
- AUDIO-03: two shots overlap, music continues; high priority events displace low; low events rejected when both effects have higher priority.
- AUDIO-04: restart clears previous voices and restarts music at first note.
- MEM-01: inspect XC16 map, static data and runtime stack. Verify constants and PSV context. Host tests do not establish target RAM use.
- INT-01: full-game integration with both players, display, and audio.

Current local validation: host tests PASS; XC16 2.10 O1 library compile and standalone link PASS (120 bytes static data, 3216 bytes program in the standalone build). The 90/90/50 demo was programmed and verified on the PIC24FJ64GA002 using MPLAB SNAP. Audible output, ISR timing, runtime stack peak and full-game behavior still require bench checks. See README.md for the host test and standalone build commands.
