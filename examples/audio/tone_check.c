/**
 * @file tone_check.c
 * @brief Play one 440 Hz tone for one second on the project audio circuit.
 * @note AI-assisted example. Build separately from the game and audio_demo.c.
 */
#include "../../code/board/board.h"
#include "../../code/audio/audio.h"

volatile bool tone_started; /**< True if routing, mixer and tone request succeeded. */

/** @brief Initialize the clock and request a single tone. Inspect tone_started. */
int main(void)
{
    board_clock_init();
    tone_started = board_audio_pin_init() && audio_init(BOARD_FCY_HZ)
                   && audio_play_tone(440u, 1000u);
#ifndef BASIC_HOST_TEST
    for (;;) { }  /* Timer3 continues driving the mixer. */
#else
    return tone_started ? 0 : 1;
#endif
}
