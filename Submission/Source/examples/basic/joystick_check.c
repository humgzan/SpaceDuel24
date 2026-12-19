/**
 * @file joystick_check.c
 * @brief Inspect both joystick positions and switch events in Watch.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Controller input: Puze Han.
 * OpenAI Codex assisted with this example and its documentation.
 * Reference: Microchip PIC24FJ64GA002 data sheet, DS39881E.
 */

#include <stdint.h>
#include <xc.h>
#include "../../code/board/board.h"

/* Filters, calibration and queues for both sticks. */
static JoystickState inputs;

/* Snapshots are published together. A nonzero inputError flags a failed read
 * or startup fault. */
volatile JoystickPlayerInput player1Input;
volatile JoystickPlayerInput player2Input;
volatile uint16_t inputError;
// Set a flag to 1 in Watch while paused, then Continue to consume one shot.
volatile uint16_t consumeP1Fire;
volatile uint16_t consumeP2Fire;

/* P1 Watch values include raw axis counts, switch level, motion percentages,
 * the pending flag and a cumulative press count. */
volatile uint16_t adcXRaw, adcYRaw, fireButtonRaw;
volatile int16_t speedX, speedY;
volatile uint16_t firePressed;
volatile uint32_t firePressCount;

/* Sample once per millisecond. Inspect both players at the Watch breakpoint.
 * The board waits for reset on startup failure. */
int main(void)
{
    JoystickConfig config;  /* Dead zone, debounce interval and axis limits. */
    JoystickPlayerInput p1, p2;  /* Matched snapshots for this tick. */
    uint16_t lastSampleMs = 0;  /* Previous sample time in ms. */

    board_clock_init();
    joystick_default_config(&config);
    // Set config.centerSamples = 0 here to use fixed calibration centers.
    if (!board_inputs_init(&inputs, &config, BOARD_FCY_HZ, board_millis())) {
        inputError = 1;
        for (;;) {
            Nop();  // INIT ERROR BREAKPOINT.
        }
    }
    /* Wait for a fresh tick. A failed read leaves the last snapshots intact. */
    for (;;) {
        uint16_t nowMs = board_millis();  /* Wrapping Timer1 tick in ms. */
        if (nowMs == lastSampleMs) {
            continue;
        }
        lastSampleMs = nowMs;
        inputError = !board_inputs_poll(&inputs, nowMs);
        if (inputError) {
            continue;
        }
        /* Each Watch flag consumes at most one press from the selected
         * queue. */
        if (consumeP1Fire) {
            (void)joystick_take_fire(&inputs, JOYSTICK_PLAYER_1);
            consumeP1Fire = 0;
        }
        if (consumeP2Fire) {
            (void)joystick_take_fire(&inputs, JOYSTICK_PLAYER_2);
            consumeP2Fire = 0;
        }
        /* Publish only after both inputs have been processed for this tick. */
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
