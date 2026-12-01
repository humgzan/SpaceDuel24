#ifndef SPACEDUEL24_DUAL_PLAYER_INPUT_EXAMPLE_H
#define SPACEDUEL24_DUAL_PLAYER_INPUT_EXAMPLE_H

/* Optional integration wrappers, generated with OpenAI Codex assistance.
 * Compile dual_player_input.c only when adopting this example, and supply
 * team_now_ms() from the existing team clock. No additional main or ISR.
 */
#include "../joystick/joystick.h"

bool input_start(uint32_t actualFcyHz);
bool input_service(void);
bool input_read(uint16_t player, JoystickPlayerInput *out);
bool input_accept_fire(uint16_t player);
bool input_begin_match(void);

#endif
