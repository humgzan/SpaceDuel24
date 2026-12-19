/**
 * @file audio_demo.c
 * @brief Mix a looping track, test tones and all eight effects.
 *
 * @author Justin Xu
 * @date 2026-12-18
 *
 * Student ID: 6069582
 * EE 2361, Fall 2026, Final Project
 *
 * OpenAI Codex assisted with the example and comments.
 * Reference: Space Duel 24 audio library, playback and mixing API.
 */

#include "../audio_example.h"

#ifndef AUDIO_HOST_TEST
#define FCY EXAMPLE_FCY_HZ
#include <libpic30.h>
#endif


/* The longest cue lasts 710 ms. Leave time for it to finish. */
#define CUE_MS 750u

/* Status codes for the board debugger and the host exit code. */
enum { DEMO_OK, SETUP_FAILED, PLAYBACK_FAILED };
volatile int demo_status;  /* Final result retained until reset. */


/* Space the cues apart. Only this standalone example waits between calls. */
static void wait_for_cue(void)
{
#ifdef AUDIO_HOST_TEST
    /* A host has no Timer3. Count the 80 us samples left in this cue. */
    uint16_t samples = (uint16_t)(CUE_MS * 12500UL / 1000UL);

    while (samples > 0u) {
        audio_test_sample();
        --samples;
    }
#else
    __delay_ms(CUE_MS);
#endif
}

/* Request the selected effect once. Return false on rejection.
 * On success, wait one cue interval before returning true. */
static bool play_cue(AudioEffect effect)
{
    if (!audio_play_effect(effect)) {
        return false;
    }

    wait_for_cue();
    return true;
}


/* Fill both slots. Return false if either shot was rejected. */
static bool fire_both(void)
{
    return audio_play_effect(AUDIO_SHOT_P1) && audio_play_effect(AUDIO_SHOT_P2);
}


/* Exercise priority, mixing, mute and stop at the default levels.
 * Return true if requests behave as expected and all voices finish idle. */
static bool play_sequence(void)
{
    audio_set_master_volume(100u);
    audio_set_music_volume(100u);
    audio_set_effect_volume(50u);

    /* Both tone slots outrank the shot, so the shot must be rejected. */
    if (!audio_play_tone(440u, 250u) || !audio_play_tone(660u, 250u)
        || audio_play_effect(AUDIO_SHOT_P1)) {
        return false;
    }
    wait_for_cue();

    if (!play_cue(AUDIO_START)) {
        return false;
    }

    /* Both players can fire while the melody and bass continue. */
    audio_start_music(AUDIO_TRACK_BATTLE);
    wait_for_cue();
    if (!fire_both()) {
        return false;
    }
    wait_for_cue();

    if (!play_cue(AUDIO_HIT)) {
        return false;
    }

    /* The explosion replaces the first of two equal-priority shots. */
    if (!fire_both() || !audio_play_effect(AUDIO_EXPLOSION)) {
        return false;
    }
    wait_for_cue();

    /* Mute leaves the music running. Listen for it to resume mid-loop. */
    audio_set_mute(true);
    wait_for_cue();
    audio_set_mute(false);
    if (!audio_is_playing()) {
        return false;
    }
    wait_for_cue();

    if (!play_cue(AUDIO_COUNTDOWN) || !play_cue(AUDIO_TIMEOUT)) {
        return false;
    }

    /* The victory cue must finish with no looping track underneath. */
    audio_stop_music();
    return play_cue(AUDIO_VICTORY) && !audio_is_playing();
}


/* Run once and store the result in demo_status.
 * Return the status on a host. On the board, wait for reset. */
int main(void)
{
    if (!audio_example_init()) {
        demo_status = SETUP_FAILED;
    } else {
        demo_status = play_sequence() ? DEMO_OK : PLAYBACK_FAILED;
        audio_reset();
    }

#ifdef AUDIO_HOST_TEST
    return demo_status;
#else
    for (;;) {
        /* Keep the final status available until reset. */
    }
#endif
}
