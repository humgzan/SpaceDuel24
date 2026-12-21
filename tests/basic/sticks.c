/** @file sticks.c
 * @brief AI-assisted replay through the actual joystick example and driver.
 */
#include <assert.h>
#include <stdlib.h>
#define main sticks_main
#include "../../examples/joystick/main.c"
#undef main

static uint16_t tick;
static JoystickRawInput raw[2] = {{512,512,1}, {512,512,1}};
void board_clock_init(void) {}
uint16_t board_millis(void) { return tick++; }

bool board_inputs_init(JoystickState *s, const JoystickConfig *cfg,
                       uint32_t hz, uint16_t now)
{
    assert(hz == 16000000UL);
    return joystick_init(s, cfg, raw, now);
}

bool board_inputs_poll(JoystickState *s, uint16_t now)
{
    assert(now <= 190);
    if (now == 70) {
        raw[0].x = 900;
        raw[1].y = 100;
        raw[0].fireLevel = 0;
    }
    if (now == 115) raw[0].fireLevel = 1;
    if (now == 150) raw[0].fireLevel = raw[1].fireLevel = 0;
    return joystick_update(s, raw, now);
}

/** @brief Sample the Watch variables after each completed poll. */
void watch_snapshot(void)
{
    unsigned now = tick - 1;
    assert(!inputError);
    if (now == 64) {
        assert(player1Input.ready && player2Input.ready);
        assert(!speedX && !speedY && !player2Input.moveX && !player2Input.moveY);
    }
    if (now == 89) assert(!firePressed && !fireButtonRaw);
    if (now == 90) {
        assert(speedX && !speedY && !player2Input.moveX && player2Input.moveY);
        assert(firePressed && firePressCount == 1 && !player2Input.pendingFire);
        consumeP1Fire = 1;
    }
    if (now == 114) assert(!firePressed && firePressCount == 1);
    if (now == 180) {
        assert(firePressCount == 2 && player1Input.pendingFire == 1);
        assert(player2Input.totalFirePresses == 1 && player2Input.pendingFire == 1);
        exit(0);
    }
}

int main(void) { return sticks_main(); }
