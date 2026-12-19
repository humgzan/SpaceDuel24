/* AI-assisted host test. Simulate the foreground loop and replace physical I/O.
 * A clock read advances synthetic time. This is not a performance benchmark. */
#include <stdint.h>
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
static unsigned t, callbacks;
static uint16_t poll_clock(void);
#define board_millis poll_clock
#define main firmware
#include "code/app/main.c"
#undef main
#undef board_millis
static jmp_buf done;
static void (*hook)(void);
static JoystickRawInput raw[2] = {{512, 512, 1}, {512, 512, 1}};
void board_clock_init(void) {}
bool board_audio_pin_init(void) { return true; }
uint16_t board_millis(void) { return (uint16_t)(60000u + t); }
bool board_inputs_init(JoystickState *s, const JoystickConfig *c, uint32_t hz, uint16_t n)
{
    assert(hz == 16000000);
    return joystick_init(s, c, raw, n);
}
bool board_inputs_poll(JoystickState *s, uint16_t n)
{
    raw[0].fireLevel = !(t >= 31500);
    raw[1].fireLevel = !(t >= 31500 && t < 31800);
    if (t >= 31800)
        raw[0].fireLevel = !(t >= 32000 && t < 34000 && t % 500 < 100);
    return joystick_update(s, raw, n);
}
void Siqi_PinsInit(void) {}
void Siqi_SPI_Init(void) {}
void Siqi_ST7796_Init(void) {}
void Siqi_ST7796_SetService(void (*f)(void)) { hook = f; }
void Siqi_ST7796_Service(void)
{
    if (hook && (++callbacks % 5000) == 0)
        hook();
}
void Siqi_ST7796_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb)
{
    (void)rgb;
    assert(x + w <= 320 && y + h <= 480);
    Siqi_ST7796_Service();
}
void Siqi_ST7796_FillScreen(uint16_t rgb) { (void)rgb; }
static uint16_t poll_clock(void)
{
    static int nesting;
    if (nesting)
        return board_millis();
    nesting = 1;
    ++t;
    if (t == 1000)
        assert(playing && sound_ready && match.seconds == 30);
    if (t == 30500)
        assert(result_shown && match.result == PEACE);
    if (t == 31900)
        assert(match.result == PLAY && match.accepted[0] == 0);
    if (t == 36000)
    {
        assert(match.result == P1_WIN && result_shown && callbacks >= 5000);
        longjmp(done, 1);
    }
    nesting = 0;
    return board_millis();
}
int main(void)
{
    if (!setjmp(done))
        firmware();
    puts("PASS calibration, wrap, timeout, restart, four hits, P1 result");
    return 0;
}
