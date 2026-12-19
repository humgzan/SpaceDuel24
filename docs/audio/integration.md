# Audio integration

[Library manual](README.md) · [Basic example](README.md#basic-example) · [Advanced example](README.md#advanced-example) · [Contributions and sources](../api.md#implementation-and-sources)

## Startup and timing

[Board startup](../../code/board/board.c) establishes a nominal 16 MHz instruction clock and starts the 1 ms Timer1 tick. After display initialization, [the application](../../code/app/main.c) calls `board_audio_pin_init()` to map OC1 to RB7/RP7 and then calls `audio_init(BOARD_FCY_HZ)`. If either call fails, the game continues silently. The driver checks the supplied clock value and cannot measure the physical clock.

| Resource | Setting | Role |
| --- | --- | --- |
| Timer1 | Priority 4 | Board time base for input, game and display scheduling |
| Timer2 and OC1 | 1:1, `PR2 = 255` | 62.5 kHz PWM on pin 16. Duty code 128 gives 50% duty at silence. |
| Timer3 | 1:1, `PR3 = 1279`, priority 3 | Computes one sample and writes `OC1RS` every 80 µs, or five PWM periods |

Call the [public API](../../code/audio/audio.h) from the foreground after successful initialization. Playback requests return immediately. Timer3 advances playback independently of display refresh and joystick polling.

## Game events

| Event | Action |
| --- | --- |
| Round start or rematch | Reset all voices and start `AUDIO_TRACK_BATTLE`. Both effect slots remain available for opening shots. |
| Accepted shot | Request `AUDIO_SHOT_P1` or `AUDIO_SHOT_P2` when the corresponding shot counter increases. |
| Hit or projectile collision | Request one `AUDIO_HIT` for the update, even if several impacts occur. |
| Clock changes to 3, 2 or 1 | Request `AUDIO_COUNTDOWN` once per change. |
| Round ends | Clear all voices first. Play `AUDIO_TIMEOUT` at zero seconds, `AUDIO_EXPLOSION` for simultaneous elimination or `AUDIO_VICTORY` for a win. Skip other cues for that update. |

Send each event once. If the [mixer](../../code/audio/audio.c) rejects a lower-priority sound, continue with the next game update. See [effect selection](README.md#effect-selection) for the two-slot replacement rule.

At the default 100/100/50 settings, the music trim falls from 250/128 to 104/128 in about 3 ms when an effect starts. It recovers in about 12 ms after the last effect. A soft limiter compresses excursions beyond 100 counts from the midpoint. Playback advances while muted. Reset preserves volume and mute settings.

## Amplifier and speakers

Use the [wiring diagrams](../resources.md#wiring-diagrams) to locate the pins and the [hardware table](README.md#hardware-and-setup) for component values. The two parallel speakers share the power reported by the [LTspice model](../../hardware/audio/ltspice/Audio_Simulation.cir). The PWM source and `RLEAK` exist only in the simulation.

## Bench checks

- **AUDIO-01** Check the carrier at pin 16. Use `audio_play_tone(440, 500)` and inspect the filtered waveform. The API accepts 100–3000 Hz and 1–5000 ms.
- **AUDIO-02** Measure the worst Timer3 interrupt duration with all voices active during LCD transfers. Check for missed 80 µs deadlines and verify the Timer1 tick.
- **AUDIO-03/04** Fire both players, check the result cue and start a rematch. Verify that previous sounds end and the music restarts.
- **MEM-01 / INT-01** Check the integrated XC16 memory map and stack margin. Measure amplifier clipping and supply current with the actual speakers.

See [host tests and recordings](examples.md) and the [project test record](../testing.md). Host tests exercise mixer logic. Timing and amplifier behavior require measurements on the board.
