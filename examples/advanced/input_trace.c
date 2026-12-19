/**
 * @file input_trace.c
 * @brief Replay a center, a full deflection and a bouncing active-low button.
 * @note AI-assisted host example. Link with code/joystick/joystick.c.
 */
#include "../../code/joystick/joystick.h"
#include <assert.h>
#include <stdio.h>

/** @brief Check the exact debounce boundary. @return Zero on success. */
int main(void)
{
    JoystickConfig config;
    JoystickButtonState button;
    JoystickState state;
    JoystickRawInput raw[2] = {{507, 504, 1}, {512, 512, 1}};
    JoystickPlayerInput first;

    joystick_default_config(&config);
    config.centerSamples = 0;
    assert(joystick_map_axis(507, &config.players[0].x, config.deadzone) == 0);
    assert(joystick_map_axis(1022, &config.players[0].x, config.deadzone) == 100);

    joystick_button_init(&button, 1, 0);
    assert(!joystick_button_update(&button, 0, 1, 20));
    assert(!joystick_button_update(&button, 1, 3, 20));
    assert(!joystick_button_update(&button, 0, 4, 20));
    assert(!joystick_button_update(&button, 0, 23, 20));
    assert(joystick_button_update(&button, 0, 24, 20) == 1);
    assert(!joystick_button_update(&button, 0, 25, 20));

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
