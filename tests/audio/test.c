#include "../../code/audio/audio.h"
#include <assert.h>
#include <stdio.h>


static void tick(unsigned long n)
{
    while (n--)
        audio_test_sample();
}


/* A single 50% tone reaches 59 counts. Two in phase reach 119 before
 * the soft limiter. Check the compressed peaks and exact idle level. */
static void test_default_mix(void)
{
    assert(AUDIO_DEFAULT_MASTER_VOLUME == 100u);
    assert(AUDIO_DEFAULT_MUSIC_VOLUME == 100u);
    assert(AUDIO_DEFAULT_EFFECT_VOLUME == 50u);

    for (unsigned n = 1; n <= 2; ++n) {
        int low = 0, high = 0;
        int expected = n == 1 ? 59 : 111;

        audio_reset();
        for (unsigned j = 0; j < n; ++j)
            assert(audio_play_tone(440, 100));

        for (unsigned i = 0; i < 1250; ++i) {
            int v = (int)audio_test_sample() - 128;
            if (v < low)
                low = v;
            if (v > high)
                high = v;
        }

        assert(low == -expected && high == expected);
        assert(!audio_is_playing() && audio_test_sample() == 128);
    }
}


static void test_tone(void)
{
    unsigned i, changes = 0;
    int last = 0;

    assert(!audio_play_tone(0, 100));
    assert(!audio_play_tone(440, 5001));
    assert(audio_play_tone(440, 1000));
    for (i = 0; i < 12500; ++i) {
        int x = audio_test_sample() > 128;
        if (x != last)
            ++changes;
        last = x;
    }
    assert(changes > 850 && changes < 900);
    assert(!audio_is_playing());
    assert(audio_test_sample() == 128);
    assert(audio_play_tone(3000, 5000));
    tick(62499);
    assert(audio_is_playing());
    tick(1);
    assert(!audio_is_playing());
}


static void test_effects(void)
{
    static const unsigned duration[] = {105, 125, 150, 430, 100, 650, 710, 380};
    unsigned i;

    for (i = 0; i < AUDIO_EFFECT_COUNT; ++i) {
        audio_reset();
        assert(audio_play_effect((AudioEffect)i));
        /* All durations ending in 5 ms may lose half a sample per segment. */
        tick((unsigned long)duration[i] * 12500 / 1000 - 2);
        assert(audio_is_playing());
        tick(2);
        assert(!audio_is_playing());
        assert(audio_test_sample() == 128);
    }

    assert(!audio_play_effect((AudioEffect)-1));
    assert(!audio_play_effect(AUDIO_EFFECT_COUNT));
    assert(audio_play_effect(AUDIO_SHOT_P1));
    assert(audio_play_effect(AUDIO_SHOT_P2));
    assert(audio_play_effect(AUDIO_EXPLOSION));
    tick(20000);
    assert(!audio_is_playing());
}


static void test_music_and_gain(void)
{
    unsigned i;

    audio_start_music(AUDIO_TRACK_BATTLE);
    assert(audio_play_effect(AUDIO_VICTORY));
    assert(audio_play_effect(AUDIO_TIMEOUT));
    assert(!audio_play_effect(AUDIO_SHOT_P1));

    audio_set_mute(true);
    for (i = 0; i < 100; ++i)
        assert(audio_test_sample() == 128);
    audio_set_mute(false);
    tick(15000);
    assert(audio_is_playing());

    audio_set_master_volume(0);
    for (i = 0; i < 100; ++i)
        assert(audio_test_sample() == 128);
    audio_stop_music();
    assert(!audio_is_playing());

    audio_set_master_volume(255);
    audio_set_music_volume(255);
    audio_set_effect_volume(255);
    audio_start_music(AUDIO_TRACK_BATTLE);
    assert(audio_play_tone(440, 1000));
    assert(audio_play_tone(440, 1000));
    for (i = 0; i < 12500; ++i) {
        uint8_t x = audio_test_sample();
        assert(x > 1 && x < 255);
    }

    audio_reset();
    assert(!audio_is_playing());
    assert(audio_test_sample() == 128);
}


int main(void)
{
    assert(!audio_init(8000000));
    assert(audio_init(16000000));
    assert(!audio_is_playing());
    assert(audio_test_sample() == 128);

    test_default_mix();
    test_tone();
    test_effects();
    test_music_and_gain();

    puts("PASS: default mix, soft limit, frequency, maximum tone duration, all effects, priority, mute, gain limits, looping music, reset");
    return 0;
}
