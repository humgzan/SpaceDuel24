/* Demo: one sample-indexed timeline for hardware and WAV.
 * Only this standalone translation unit contains the demo scheduler. */
#define DEMO_SAMPLES 104375UL

/* No foreground client changes the defaults in this standalone program.
 * Compile the fixed tones into segments to keep division out of Timer3.
 * Each tone ends before the next one starts, so slot A is always free. */
static const Segment demo_tones[] = {
    SEG( 440, 500, 0, SINE, 240, 0),
    SEG( 880, 500, 0, SINE, 240, 0),
    SEG(1320, 500, 0, SINE, 240, 0)
};

static uint32_t demo_position;

static void demo_tick(void)
{
    switch (demo_position) {
    case 0:
        audio_reset();
        begin(&voice[EFFECT_A], &demo_tones[0], 1, 4, 0);
        break;
    case 8125:
        begin(&voice[EFFECT_A], &demo_tones[1], 1, 4, 0);
        break;
    case 16250:
        begin(&voice[EFFECT_A], &demo_tones[2], 1, 4, 0);
        break;

    case 24375:
        audio_play_effect(AUDIO_START);
        break;

    case 31875:
        audio_start_music(AUDIO_TRACK_BATTLE);
        break;
    case 44375:
        audio_play_effect(AUDIO_SHOT_P1);
        audio_play_effect(AUDIO_SHOT_P2);
        break;
    case 50625:
        audio_play_effect(AUDIO_HIT);
        break;
    case 56875:
        audio_play_effect(AUDIO_EXPLOSION);
        break;
    case 66875:
        audio_play_effect(AUDIO_COUNTDOWN);
        break;

    case 73125:
        audio_stop_music();
        audio_play_effect(AUDIO_TIMEOUT);
        break;
    case 85625:
        audio_play_effect(AUDIO_VICTORY);
        break;
    default:
        break;
    }

    if (++demo_position == DEMO_SAMPLES)
        demo_position = 0;
}


#ifdef AUDIO_HOST_TEST
#include <stdio.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

int main(void)
{
    uint32_t i;

#ifdef _WIN32
    /* Prevent CRLF translation from corrupting unsigned PCM on Windows. */
    if (_setmode(_fileno(stdout), _O_BINARY) == -1)
        return 1;
#endif

    if (!audio_init(16000000UL))
        return 1;

    for (i = 0; i < DEMO_SAMPLES; ++i)
        if (putchar(audio_test_sample()) == EOF)
            return 1;

    return fflush(stdout) == EOF;
}

#else
#pragma config FNOSC = FRCPLL, POSCMOD = NONE, IESO = OFF
#pragma config FCKSM = CSDCMD, GCP = OFF, GWRP = OFF
#pragma config FWDTEN = OFF, JTAGEN = OFF, ICS = PGx1, IOL1WAY = OFF

int main(void)
{
    CLKDIVbits.RCDIV = 0;
    while (!OSCCONbits.LOCK) {}

    LATBbits.LATB7 = 0;
    TRISBbits.TRISB7 = 0;
    __builtin_write_OSCCONL(OSCCON & 0xBF);
    RPOR3bits.RP7R = 18;
    __builtin_write_OSCCONL(OSCCON | 0x40);

    if (!audio_init(16000000UL))
        while (1) {}

    while (1) {}
}
#endif
