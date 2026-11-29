/* OPTIONAL TEAM INTEGRATION EXAMPLE - not a firmware entry point.
 * Generated with OpenAI Codex assistance for Puzehan.
 * Contains no main, ISR, oscillator setup or configuration pragmas.
 * The team supplies team_now_ms(); adopt these wrappers only if needed.
 * Keep outside the MPLAB source list unless intentionally integrating it.
 * If moved, update the relative board.h include path.
 */
#include "../../code/board/board.h"
#include <stddef.h>

extern uint16_t team_now_ms(void);  // TEAM: 共享毫秒时基。

static JoystickState inputs;
static bool input_started;
static bool input_fault;

bool input_start(uint32_t actualFcyHz)
{
    JoystickConfig config;
    joystick_default_config(&config);
    input_started = board_inputs_init(
        &inputs, &config, actualFcyHz, team_now_ms());
    input_fault = !input_started;
    return input_started;
}

// TEAM: 主循环中每 1~5 ms 调用；失败时不使用旧移动数据。
bool input_service(void)
{
    if (!input_started) {
        return false;
    }
    input_fault = !board_inputs_poll(&inputs, team_now_ms());
    return !input_fault;
}

// 游戏每次更新分别获取 P1/P2。此函数不会消费开火。
bool input_read(uint16_t player, JoystickPlayerInput *out)
{
    return input_started && !input_fault &&
           joystick_get_player(&inputs, player, out) && out->ready;
}

// 游戏能接受一发时调用一次。
bool input_accept_fire(uint16_t player)
{
    JoystickPlayerInput snapshot;
    return input_read(player, &snapshot) &&
           joystick_take_fire(&inputs, player);
}
