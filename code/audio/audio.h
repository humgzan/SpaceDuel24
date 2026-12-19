/**
 * @file audio.h
 * @brief Music and effects using Timer2, OC1 and Timer3. Public interface.
 * @details See the paired source for hardware behavior and timing.
 * @note AI-assisted documentation and refactoring. See docs/contributions.md.
 */
#ifndef SPACE_DUEL_24_AUDIO_H
#define SPACE_DUEL_24_AUDIO_H

#include <stdint.h>
#include <stdbool.h>

/* Game defaults. Regenerate standalone copies before comparing their levels. */
#define AUDIO_DEFAULT_MASTER_VOLUME 100u /**< Initial overall gain in percent. */
#define AUDIO_DEFAULT_MUSIC_VOLUME 100u /**< Initial music gain in percent. */
#define AUDIO_DEFAULT_EFFECT_VOLUME 50u /**< Initial effect gain in percent. */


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


/**
 * @brief Initialize audio playback.
 * @param[in] instruction_hz Instruction frequency in Hz, 16000000 required.
 * @return Starts PWM and sampling, clears voices and restores default levels. Other clock
 *         values return false without changing playback.
 */
bool audio_init(uint32_t instruction_hz);

/* Stop all voices; preserve mute and all three volume settings. */
/**
 * @brief Silence music and effects.
 * @details Stops all voices and restores the solo music gain. Retains volume and mute
 *         settings.
 */
void audio_reset(void);


/* Starts/restarts looping original music. Invalid track ignored. */
/**
 * @brief Start a looping track.
 * @param[in] track Track identifier.
 * @details Starts or restarts the looping melody and bass. An unknown track has no effect.
 */
void audio_start_music(AudioTrack track);

/* Stop both music voices; leave effects untouched. */
/**
 * @brief Stop music only.
 * @details Stops both music voices while active effects continue.
 */
void audio_stop_music(void);


/* Two effect slots. Free slots first; equal/higher priority may steal the
 * lowest priority slot (ties select the first). Returns false for invalid or
 * rejected events. Call once per game event, not continuously while held. */
/**
 * @brief Request a single sound effect.
 * @param[in] effect One event identifier.
 * @return True if accepted. False before initialization, for an invalid ID or when both slots
 *         have higher priority. There is no queue.
 */
bool audio_play_effect(AudioEffect effect);

/* Request a priority-4 sine tone, 100..3000 Hz for 1..5000 ms.
 * Returns false before initialization or on invalid arguments. A free slot
 * is preferred. Otherwise the lowest-priority effect is replaced. */
/**
 * @brief Play a diagnostic tone.
 * @param[in] hz Tone frequency, 100 to 3000 Hz.
 * @param[in] duration_ms Tone length, 1 to 5000 ms.
 * @return Requests a priority-4 sine tone. Returns false before initialization or for invalid
 *         arguments.
 */
bool audio_play_tone(uint16_t hz, uint16_t duration_ms);


/* Volume changes apply without restarting a voice. Each percentage caps at 100.
 * Master scales both groups. Music controls melody and bass. Effects include
 * the two sound slots and any test tone playing in them. */
/**
 * @brief Set overall gain.
 * @param[in] percent Percentage from 0 to 100.
 * @details Scales both groups. Default 100%.
 */
void audio_set_master_volume(uint8_t percent);

/**
 * @brief Set music gain.
 * @param[in] percent Percentage from 0 to 100.
 * @details Scales melody and bass without restarting the track. Default 100%.
 */
void audio_set_music_volume(uint8_t percent);

/**
 * @brief Set effect gain.
 * @param[in] percent Percentage from 0 to 100.
 * @details Scales both effect slots, including the tone. Default 50%.
 */
void audio_set_effect_volume(uint8_t percent);

/* Mute does not pause playback. */
/**
 * @brief Mute or restore output.
 * @param[in] mute True to silence output.
 * @details True silences the output. Voice timing continues.
 */
void audio_set_mute(bool mute);

/* True while any voice is active, even if muted or its volume is zero. */
/**
 * @brief Check active voices.
 * @return True while any voice is active, even if muted or set to zero volume.
 */
bool audio_is_playing(void);


#ifdef AUDIO_HOST_TEST
/* Advance one 80 us sample in a single-threaded host test. Returns the
 * unsigned PWM duty code, with silence at 128. Absent on the device. */
/**
 * @brief Advance the host mixer by one sample.
 * @return Advances the same mixer by one sample and returns the duty code. Silence is 128.
 */
uint8_t audio_test_sample(void);
#endif

#endif
