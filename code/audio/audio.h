#ifndef SPACE_DUEL_24_AUDIO_H
#define SPACE_DUEL_24_AUDIO_H

#include <stdint.h>
#include <stdbool.h>

/* User-selected playback defaults. Demo and simulation share this source. */
#define AUDIO_DEFAULT_MASTER_VOLUME 90u
#define AUDIO_DEFAULT_MUSIC_VOLUME 90u
#define AUDIO_DEFAULT_EFFECT_VOLUME 50u
/* Public API contract: initialize successfully before any other call.
 * All playback requests are nonblocking; no allocation or delay is performed.
 * Board clock must actually match the supplied FCY; the API cannot measure it.
 * Timer3 priority 3 and Timer2/OC1 ownership require team agreement.
 * Foreground calls only.
 * Board must map OC1 to RP7, configure RB7 output and establish FCY first.
 * Owns Timer2, Timer3 and OC1; no other hardware resources. */
typedef enum {
    AUDIO_SHOT_P1, AUDIO_SHOT_P2, AUDIO_HIT, AUDIO_EXPLOSION,
    AUDIO_COUNTDOWN, AUDIO_TIMEOUT, AUDIO_VICTORY, AUDIO_START,
    AUDIO_EFFECT_COUNT
} AudioEffect;
typedef enum { AUDIO_TRACK_BATTLE, AUDIO_TRACK_COUNT } AudioTrack;
/* FCY must be 16000000 Hz nominal. Returns false for unsupported clock. */
bool audio_init(uint32_t instruction_hz);
/* Stop all voices; preserve mute and all three volume settings. */
void audio_reset(void);
/* Starts/restarts looping original music. Invalid track ignored. */
void audio_start_music(AudioTrack track);
/* Stop both music voices; leave effects untouched. */
void audio_stop_music(void);
/* Two effect slots. Free slots first; equal/higher priority may steal the
 * lowest priority slot (ties select the first). Returns false for invalid or
 * rejected events. Call once per game event, not continuously while held. */
bool audio_play_effect(AudioEffect effect);
/* Fixed test tone, 100..3000 Hz, 1..5000 ms; replaces lowest priority voice. */
bool audio_play_tone(uint16_t hz, uint16_t duration_ms);
/* Values are percent, clamped at 100. */
void audio_set_master_volume(uint8_t percent);
void audio_set_music_volume(uint8_t percent);
void audio_set_effect_volume(uint8_t percent);
/* Mute does not pause playback. */
void audio_set_mute(bool mute);
/* True while any voice is active, even if muted or its volume is zero. */
bool audio_is_playing(void);
#ifdef AUDIO_HOST_TEST
uint8_t audio_test_sample(void);
#endif
#endif
