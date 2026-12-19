/* STANDALONE DUAL-PLAYER INPUT TEST for Puzehan's team contribution.
 * Generated with OpenAI Codex assistance; P1 hardware measurements supplied
 * by Puzehan. Team usage and ownership are documented in
 * docs/joystick-integration.md.
 *
 * TEAM INTEGRATION: replace this test entry point with the game's main.
 * board_inputs_init/poll and joystick_get_player/take_fire are the reusable
 * interfaces. Supply actual FCY and the shared millisecond timestamp.
 * Use the production board clock, Timer1 ISR and configuration bits.
 * Watch player1Input/player2Input, inputError and the consume flags below.
 * Legacy P1 Watch names are retained. firePressed now means a queued shot
 * is pending, so it stays set until the game consumes the event.
 * Keep both sticks centered for the first 64 updates (about 64 ms).
 */
#include <stdint.h>
#include <xc.h>
#include "../../code/board/board.h"

static JoystickState inputs;

volatile JoystickPlayerInput player1Input;
volatile JoystickPlayerInput player2Input;
volatile uint16_t inputError;
// Set a flag to 1 in Watch while paused, then Continue to consume one shot.
volatile uint16_t consumeP1Fire;
volatile uint16_t consumeP2Fire;
volatile uint16_t adcXRaw, adcYRaw, fireButtonRaw;
volatile int16_t speedX, speedY;
volatile uint16_t firePressed;
volatile uint32_t firePressCount;

int main(void)
{
    JoystickConfig config;
    JoystickPlayerInput p1, p2;
    uint16_t lastSampleMs = 0;

    board_clock_init();
    joystick_default_config(&config);
    // Set config.centerSamples = 0 here to use fixed calibration centers.
    if (!board_inputs_init(&inputs, &config, BOARD_FCY_HZ, board_millis())) {
        inputError = 1;
        for (;;) {
            Nop();  // INIT ERROR BREAKPOINT.
        }
    }
    for (;;) {
        uint16_t nowMs = board_millis();
        if (nowMs == lastSampleMs) {
            continue;
        }
        lastSampleMs = nowMs;
        inputError = !board_inputs_poll(&inputs, nowMs);
        if (inputError) {
            continue;
        }
        if (consumeP1Fire) {
            (void)joystick_take_fire(&inputs, JOYSTICK_PLAYER_1);
            consumeP1Fire = 0;
        }
        if (consumeP2Fire) {
            (void)joystick_take_fire(&inputs, JOYSTICK_PLAYER_2);
            consumeP2Fire = 0;
        }
        (void)joystick_get_player(&inputs, JOYSTICK_PLAYER_1, &p1);
        (void)joystick_get_player(&inputs, JOYSTICK_PLAYER_2, &p2);
        player1Input = p1;
        player2Input = p2;
        adcXRaw = p1.rawX;
        adcYRaw = p1.rawY;
        fireButtonRaw = p1.fireRaw;
        speedX = p1.moveX;
        speedY = p1.moveY;
        firePressed = (p1.pendingFire != 0u);
        firePressCount = p1.totalFirePresses;
        Nop();  // WATCH BREAKPOINT: both player snapshots are updated.
    }
}
