/**
 * @file input_trace.c
 * @brief Replay joystick movement and switch bounce without hardware.
 *
 * @author Jason Zhang (input replay example)
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Joystick library: Puze Han.
 * OpenAI Codex assisted with this example and its documentation.
 * Reference: Space Duel 24 game, board, input, display and audio APIs.
 */

#include "../../code/joystick/joystick.h"
#include <assert.h>
#include <stdio.h>

/* Return zero if all checks pass. Keep assertions enabled for the replay. */
int main(void)
{
    JoystickConfig config;  /* Fixed axis settings and debounce interval. */
    JoystickButtonState button;  /* Isolated active-low switch. */
    JoystickState state;  /* Independent queues for both players. */
    /* Initial X and Y counts and released switch levels for both players. */
    JoystickRawInput raw[2] = {{507, 504, 1}, {512, 512, 1}};
    JoystickPlayerInput first;  /* Snapshot of P1 after the press. */

    /* Use fixed centers to isolate the mapping from startup averaging. */
    joystick_default_config(&config);
    config.centerSamples = 0;
    assert(joystick_map_axis(507, &config.players[0].x, config.deadzone) == 0);
    assert(joystick_map_axis(1022, &config.players[0].x, config.deadzone) == 100);

    /* The bounce at 3 ms restarts the interval. The next stable low
     * qualifies at 24 ms. */
    joystick_button_init(&button, 1, 0);
    assert(!joystick_button_update(&button, 0, 1, 20));
    assert(!joystick_button_update(&button, 1, 3, 20));
    assert(!joystick_button_update(&button, 0, 4, 20));
    assert(!joystick_button_update(&button, 0, 23, 20));
    assert(joystick_button_update(&button, 0, 24, 20) == 1);
    assert(!joystick_button_update(&button, 0, 25, 20));

    /* Replay full deflection with one held press. The queue must empty after
     * one read. */
    assert(joystick_init(&state, &config, raw, 0));
    raw[0].x = 1022;
    raw[0].fireLevel = 0;
    assert(joystick_update(&state, raw, 5));
    assert(joystick_update(&state, raw, 25));
    assert(joystick_get_player(&state, JOYSTICK_PLAYER_1, &first));
    assert(first.moveX == 100 && first.moveY == 0);
    assert(joystick_take_fire(&state, JOYSTICK_PLAYER_1));
    assert(!joystick_take_fire(&state, JOYSTICK_PLAYER_1));
    puts("PASS center, full scale, bounce, one queued shot");
    return 0;
}
