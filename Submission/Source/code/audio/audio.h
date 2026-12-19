/**
 * @file audio.h
 * @brief Mix looping music and two sound effects on one PIC24 PWM output.
 *
 * @author Justin Xu
 * @date 2026-12-18
 *
 * Student ID: 6069582
 * EE 2361, Fall 2026, Final Project
 *
 * The team tested the hardware, selected the timers and tuned the levels.
 * Justin Xu wrote the original public API and data types.
 * OpenAI Codex assisted with later revisions, formatting and comments.
 *
 * Reference: Microchip PIC24FJ64GA002 data sheet, DS39881E.
 */

#ifndef SPACE_DUEL_24_AUDIO_H
#define SPACE_DUEL_24_AUDIO_H

#include <stdbool.h>
#include <stdint.h>


/* Initial levels in percent. Master gain applies to both groups. */
#define AUDIO_DEFAULT_MASTER_VOLUME  100u
#define AUDIO_DEFAULT_MUSIC_VOLUME   100u
#define AUDIO_DEFAULT_EFFECT_VOLUME   50u


/** One-shot sounds. Higher priorities can interrupt lower ones. */
typedef enum {
    AUDIO_SHOT_P1,      /**< Priority 1. Square-wave shot. */
    AUDIO_SHOT_P2,      /**< Priority 1. Triangle-wave shot. */
    AUDIO_HIT,          /**< Priority 2. Short impact. */
    AUDIO_EXPLOSION,    /**< Priority 3. Fading noise. */
    AUDIO_COUNTDOWN,    /**< Priority 2. One countdown tick. */
    AUDIO_TIMEOUT,      /**< Priority 4. End of a timed round. */
    AUDIO_VICTORY,      /**< Priority 4. Rising fanfare. */
    AUDIO_START,        /**< Priority 3. Round start. */
    AUDIO_EFFECT_COUNT  /**< Number of effects. Invalid as a sound ID. */
} AudioEffect;

/** Looping tracks. Each track reserves the melody and bass voices. */
typedef enum {
    AUDIO_TRACK_BATTLE,  /**< A 1.68 s loop with a short melody rest. */
    AUDIO_TRACK_COUNT    /**< Number of tracks. Invalid as a track ID. */
} AudioTrack;


/**
 * @brief Initialize the mixer with all voices idle and mute off.
 * @param[in] instruction_hz Actual instruction clock in Hz. Must be 16000000.
 * @return True on success. An unsupported clock returns false and leaves
 *         playback unchanged.
 *
 * Set the clock first. Configure RB7 as an output and route OC1 to RP7.
 * A different board can route OC1 to another compatible output pin.
 * Reserve Timer2 and OC1 for 62.5 kHz PWM and Timer3 for 12.5 kHz sampling.
 * Allow priority 3 interrupts. The driver cannot measure the clock.
 *
 * Call the API from foreground code only. Start playback only after
 * initialization succeeds. Playback is nonblocking.
 * A second successful call stops playback and restores all default levels.
 *
 * @code
 * if (audio_init(16000000UL)) {
 *     audio_play_tone(440u, 500u);
 * }
 * @endcode
 */
bool audio_init(uint32_t instruction_hz);

/**
 * @brief Stop all voices and restore the solo music gain.
 * Volume levels and mute state are preserved. The PWM output stays enabled.
 */
void audio_reset(void);


/**
 * @brief Start both music voices at the beginning of a loop.
 * Active effects continue playing.
 * @param[in] track Track to start or restart. Unknown IDs have no effect.
 */
void audio_start_music(AudioTrack track);

/** @brief Silence the melody and bass without interrupting effects. */
void audio_stop_music(void);


/**
 * @brief Request one sound per event. No requests are queued.
 * @param[in] effect Sound to play once.
 * @return True if started. Returns false before initialization, for an
 *         invalid ID or when both slots have higher priority.
 *
 * The mixer uses a free slot first. When both slots are busy, it replaces
 * the lower priority sound if the request matches or beats its priority.
 * If both slots have equal priority, it replaces slot A.
 */
bool audio_play_effect(AudioEffect effect);

/**
 * @brief Play a sine tone in an effect slot at priority 4.
 * @param[in] hz Frequency in Hz, from 100 to 3000 inclusive.
 * @param[in] duration_ms Length in ms, from 1 to 5000 inclusive.
 * @return True if started. Returns false before initialization or if
 *         either argument is out of range.
 *
 * The tone can replace an active sound, including another priority 4 tone.
 */
bool audio_play_tone(uint16_t hz, uint16_t duration_ms);


/**
 * @brief Scale music and effects together without restarting playback.
 * @param[in] percent Master level. Values above 100 are capped at 100.
 */
void audio_set_master_volume(uint8_t percent);

/**
 * @brief Set the level of the melody and bass.
 * @param[in] percent Music level. Values above 100 are capped at 100.
 */
void audio_set_music_volume(uint8_t percent);

/**
 * @brief Set the level of both effect slots, including test tones.
 * @param[in] percent Effect level. Values above 100 are capped at 100.
 */
void audio_set_effect_volume(uint8_t percent);

/**
 * @brief Silence or restore the output while playback time advances.
 * @param[in] mute True for silence. False restores the current levels.
 */
void audio_set_mute(bool mute);

/**
 * @brief Check playback state independently of mute.
 * @return True while a voice is active, even during a rest or at zero volume.
 *         Returns false when all four voices are idle.
 */
bool audio_is_playing(void);


#ifdef AUDIO_HOST_TEST
/**
 * @brief Advance the mixer by 80 us in a single-threaded host test.
 * @return One unsigned 8-bit PWM duty code. Silence is 128.
 *
 * Define AUDIO_HOST_TEST for the driver and test program to omit PIC24 I/O.
 */
uint8_t audio_test_sample(void);
#endif

#endif /* SPACE_DUEL_24_AUDIO_H */
