/**
 * @file audio_tone.c
 * @brief Play 440 Hz for one second, then leave the output silent.
 *
 * @author Justin Xu
 * @date 2026-12-18
 *
 * Student ID: 6069582
 * EE 2361, Fall 2026, Final Project
 *
 * OpenAI Codex assisted with the example and comments.
 * Reference: Space Duel 24 audio library, tone playback API.
 */

#include "../audio_example.h"


/* True if setup succeeded and the mixer accepted the tone. */
volatile bool tone_started;


/* Request one 440 Hz tone and record success in tone_started.
 * Timer3 plays the tone. The program waits for reset and never returns. */
int main(void)
{
    tone_started = audio_example_init() && audio_play_tone(440u, 1000u);

    for (;;) {
        /* Keep the timers running after the request returns. */
    }
}
