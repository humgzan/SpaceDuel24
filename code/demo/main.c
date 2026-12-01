/* STANDALONE DUAL-PLAYER INPUT DEMO.
 * Copied from Puzehan's local test main; generated with OpenAI Codex assistance.
 * Build a separate demo target with SPACEDUEL_INPUT_DEMO defined. Without
 * that macro this file defines no main, ISR or configuration words.
 * See docs/joystick-demo.md for the exact four source files and Watch steps.
 * Demo only: nominal FCY=4 MHz, PGx1, Timer1=1 ms. Do not combine this entry
 * point/configuration with the team's main, Timer1 ISR or config_bits.c.
 */
#if defined(SPACEDUEL_INPUT_DEMO)
#include <xc.h>
#pragma config FNOSC = FRC
#pragma config POSCMOD = NONE
#pragma config IESO = OFF
#pragma config FWDTEN = OFF
#pragma config JTAGEN = OFF
#pragma config ICS = PGx1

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

#endif /* SPACEDUEL_INPUT_DEMO */
