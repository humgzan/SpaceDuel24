/* STANDALONE DUAL-PLAYER INPUT TEST for Puzehan's team contribution.
 * Generated with OpenAI Codex assistance; P1 hardware measurements supplied
 * by Puzehan. Team usage and ownership are documented in
 * docs/joystick-integration.md.
 *
 * TEAM INTEGRATION: replace this test entry point with the game's main.
 * board_inputs_init/poll and joystick_get_player/take_fire are the reusable
 * interfaces. Supply actual FCY and the shared millisecond timestamp.
 * Test clock settings live in board/config_bits.c. This test's Timer1 ISR
 * must be replaced by the team's single shared time base during integration.
 *
 * Watch player1Input/player2Input, inputError and the consume flags below.
 * Legacy P1 Watch names are retained. firePressed now means a queued shot
 * is pending, so it stays set until the game consumes the event.
 * Keep both sticks centered for the first 64 updates (about 64 ms).
 */
#include <stdint.h>
#include <xc.h>
#include "../board/board.h"

static JoystickState inputs;
static volatile uint16_t testMilliseconds;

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

// TEST ONLY: 16-bit tick is atomic to read on this 16-bit MCU.
void __attribute__((interrupt, no_auto_psv)) _T1Interrupt(void)
{
    IFS0bits.T1IF = 0;
    ++testMilliseconds;
}

static void startTestTimer(void)
{
    T1CON = 0;
    T1CONbits.TCKPS = 1;
    TMR1 = 0;
    PR1 = 499;  // Test FCY = 4 MHz, prescaler 1:8, tick = 1 ms.
    IFS0bits.T1IF = 0;
    IPC0bits.T1IP = 4;
    IEC0bits.T1IE = 1;
    T1CONbits.TON = 1;
}

int main(void)
{
    JoystickConfig config;
    JoystickPlayerInput p1, p2;
    uint16_t lastSampleMs = 0;

    joystick_default_config(&config);
    // Set config.centerSamples = 0 here to use fixed calibration centers.
    if (!board_inputs_init(&inputs, &config, 4000000ul, 0u)) {
        inputError = 1;
        for (;;) {
            Nop();  // INIT ERROR BREAKPOINT.
        }
    }
    startTestTimer();
    for (;;) {
        uint16_t nowMs = testMilliseconds;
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
