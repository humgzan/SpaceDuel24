/** @file tone.c
 * @brief AI-assisted test of the tone request, synthesized pitch and silence.
 */
#include <assert.h>
#define main tone_main
#include "../../examples/audio/tone_check.c"
#undef main

static bool routed;
void board_clock_init(void) {}
bool board_audio_pin_init(void) { return routed; }

int main(void)
{
    assert(tone_main() != 0 && !tone_started);
    routed = true;
    assert(tone_main() == 0 && tone_started);
    unsigned rises = 0, previous = 128;
    for (unsigned i = 0; i < 12500; ++i) {
        unsigned sample = audio_test_sample();
        if (previous <= 128 && sample > 128) ++rises;
        previous = sample;
    }
    assert(rises >= 438 && rises <= 442);
    for (unsigned i = 0; i < 1250; ++i) assert(audio_test_sample() == 128);
    return 0;
}
