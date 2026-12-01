/* OPTIONAL TEAM INTEGRATION EXAMPLE - not a firmware entry point.
 * Generated with OpenAI Codex assistance for Puzehan.
 * Contains no main, ISR, oscillator setup or configuration pragmas.
 * The team supplies team_now_ms() from its shared 1 ms time base.
 * Keep outside the MPLAB source list unless intentionally integrating it.
 * If moved, update the relative board.h include path.
 */
#include "dual_player_input.h"
#include "../board/board.h"

extern uint16_t team_now_ms(void);

static JoystickState inputs;
static bool input_started;
static bool input_fault;
static uint16_t last_input_ms;

bool input_start(uint32_t actualFcyHz)
{
    JoystickConfig config;
    uint16_t now_ms = team_now_ms();
    joystick_default_config(&config);
    input_started = board_inputs_init(&inputs, &config, actualFcyHz, now_ms);
    input_fault = !input_started;
    last_input_ms = now_ms;
    return input_started;
}

// Call frequently from the foreground; sample on the shared 5 ms schedule.
// Rendering must not block service beyond the team's timing budget.
bool input_service(void)
{
    uint16_t now_ms;
    if (!input_started) {
        return false;
    }
    now_ms = team_now_ms();
    if ((uint16_t)(now_ms - last_input_ms) < BOARD_INPUT_POLL_MS) {
        return !input_fault;
    }
    input_fault = !board_inputs_poll(&inputs, now_ms);
    if (!input_fault) {
        last_input_ms = now_ms;
    }
    return !input_fault;
}

// Read without consuming events. Reject stale input if service was blocked.
bool input_read(uint16_t player, JoystickPlayerInput *out)
{
    return input_started && !input_fault &&
           (uint16_t)(team_now_ms() - last_input_ms) <= BOARD_INPUT_POLL_MS &&
           joystick_get_player(&inputs, player, out) && out->ready;
}

// Call only when the game can accept one shot (slot and cooldown available).
bool input_accept_fire(uint16_t player)
{
    JoystickPlayerInput snapshot;
    return input_read(player, &snapshot) &&
           joystick_take_fire(&inputs, player);
}

// GAME-08: call immediately before starting/restarting a match. Get a fresh
// sample first, then discard old requests and suppress already-held presses.
// Return false if sampling fails; the game should wait or handle the fault.
bool input_begin_match(void)
{
    uint16_t now_ms;
    if (!input_started) {
        return false;
    }
    now_ms = team_now_ms();
    input_fault = !board_inputs_poll(&inputs, now_ms);
    if (input_fault) {
        return false;
    }
    last_input_ms = now_ms;
    return joystick_reset_fire(&inputs, JOYSTICK_PLAYER_1) &&
           joystick_reset_fire(&inputs, JOYSTICK_PLAYER_2);
}
