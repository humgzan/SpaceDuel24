/* Generated standalone demo: compile this file alone. */
#ifndef SPACE_DUEL_24_AUDIO_H
#define SPACE_DUEL_24_AUDIO_H

#include <stdint.h>
#include <stdbool.h>

/* Game defaults. Regenerate standalone copies before comparing their levels. */
#define AUDIO_DEFAULT_MASTER_VOLUME 100u
#define AUDIO_DEFAULT_MUSIC_VOLUME 100u
#define AUDIO_DEFAULT_EFFECT_VOLUME 50u


/* Public API contract: initialize successfully before any other call.
 * All playback requests are nonblocking; no allocation or delay is performed.
 * Board clock must actually match the supplied FCY; the API cannot measure it.
 * Timer3 priority 3 and Timer2/OC1 ownership require team agreement.
 * Foreground calls only.
 * Board must map OC1 to RP7, configure RB7 output and establish FCY first.
 * Owns Timer2, Timer3 and OC1; no other hardware resources. */
typedef enum {
    AUDIO_SHOT_P1, AUDIO_SHOT_P2, AUDIO_HIT, AUDIO_EXPLOSION,
    AUDIO_COUNTDOWN, AUDIO_TIMEOUT, AUDIO_VICTORY, AUDIO_START,
    AUDIO_EFFECT_COUNT
} AudioEffect;

typedef enum { AUDIO_TRACK_BATTLE, AUDIO_TRACK_COUNT } AudioTrack;


/* FCY must be 16000000 Hz nominal. Returns false for unsupported clock. */
bool audio_init(uint32_t instruction_hz);

/* Stop all voices; preserve mute and all three volume settings. */
void audio_reset(void);


/* Starts/restarts looping original music. Invalid track ignored. */
void audio_start_music(AudioTrack track);

/* Stop both music voices; leave effects untouched. */
void audio_stop_music(void);


/* Two effect slots. Free slots first; equal/higher priority may steal the
 * lowest priority slot (ties select the first). Returns false for invalid or
 * rejected events. Call once per game event, not continuously while held. */
bool audio_play_effect(AudioEffect effect);

/* Request a priority-4 sine tone, 100..3000 Hz for 1..5000 ms.
 * Returns false before initialization or on invalid arguments. A free slot
 * is preferred. Otherwise the lowest-priority effect is replaced. */
bool audio_play_tone(uint16_t hz, uint16_t duration_ms);


/* Volume changes apply without restarting a voice. Each percentage caps at 100.
 * Master scales both groups. Music controls melody and bass. Effects include
 * the two sound slots and any test tone playing in them. */
void audio_set_master_volume(uint8_t percent);
void audio_set_music_volume(uint8_t percent);
void audio_set_effect_volume(uint8_t percent);

/* Mute does not pause playback. */
void audio_set_mute(bool mute);

/* True while any voice is active, even if muted or its volume is zero. */
bool audio_is_playing(void);


#ifdef AUDIO_HOST_TEST
/* Advance one 80 us sample in a single-threaded host test. Returns the
 * unsigned PWM duty code, with silence at 128. Absent on the device. */
uint8_t audio_test_sample(void);
#endif

#endif

/* SpaceDuel24 four-voice, allocation-free audio synthesizer.
 * AI-assisted draft; see docs/audio/integration.md for ownership and validation.
 * PIC24: Timer2/OC1 emit 62.5 kHz PWM; Timer3 computes one sample every 80 us.
 * Host: AUDIO_HOST_TEST removes hardware access and exposes the same sample path.
 * Public playback functions are foreground-only; internal voice state is accessed
 * under a Timer3 interrupt lock, with compiler barriers on the target. Do not call
 * this API from arbitrary ISRs or concurrent host threads. The generated demo is
 * a special single-threaded scheduler, not the production integration pattern.
 */


#include <string.h>

#ifndef AUDIO_HOST_TEST
#include <xc.h>
#endif


/* DDS phase wraps modulo 65536; duration conversion truncates fractional samples.
 * The public 5000 ms limit fits the 16-bit sample counter (62500 samples). */
#define RATE 12500UL
#define STEP(hz) ((uint16_t)(((uint32_t)(hz) * 65536UL + RATE / 2) / RATE))
#define MS(ms) ((uint16_t)((uint32_t)(ms) * RATE / 1000UL))
#define COUNT(a) ((uint8_t)(sizeof(a) / sizeof((a)[0])))
#define SEG(hz, ms, sw, w, g, d) {STEP(hz), MS(ms), sw, w, g, d}

enum { SQUARE, TRIANGLE, NOISE, SINE };
enum { MELODY, EFFECT_A, EFFECT_B, BASS, VOICES };

static const int8_t sine[32] = {
       0,   25,   49,   71,   90,  106,  117,  125,
     127,  125,  117,  106,   90,   71,   49,   25,
       0,  -25,  -49,  -71,  -90, -106, -117, -125,
    -127, -125, -117, -106,  -90,  -71,  -49,  -25
};

/* Immutable segment: DDS increment, duration in samples, signed sweep per
 * 16 samples, waveform, initial 0..255 envelope and decrement per 16 samples. */
typedef struct {
    uint16_t step, count;
    int16_t sweep;
    uint8_t wave, gain, decay;
} Segment;

/* Mutable oscillator state. Cached segment fields avoid table reads per sample.
 * seq points to static assets or per-effect-slot tone storage, never stack data. */
typedef struct {
    const Segment *seq;
    uint16_t phase, step, left, elapsed, noise;
    int16_t sweep;
    uint8_t envelope, wave, decay;
    uint8_t index, size, priority, loop, active;
} Voice;


/* Original melodies/effects; sweep is phase-increment change per 16 samples (1.28 ms). */
static const Segment battle[] = {
    SEG(660, 140, 0, TRIANGLE, 85, 0),
    SEG(440, 140, 0, TRIANGLE, 85, 0),
    SEG(523, 140, 0, TRIANGLE, 85, 0),
    SEG(440, 140, 0, TRIANGLE, 85, 0),
    SEG(588, 140, 0, TRIANGLE, 85, 0),
    SEG(392, 140, 0, TRIANGLE, 85, 0),
    SEG(494, 140, 0, TRIANGLE, 85, 0),
    SEG(392, 140, 0, TRIANGLE, 85, 0),
    SEG(523, 140, 0, TRIANGLE, 85, 0),
    SEG(660, 140, 0, TRIANGLE, 85, 0),
    SEG(440, 140, 0, TRIANGLE, 85, 0),
    SEG(  0, 140, 0, TRIANGLE,  0, 0)
};

static const Segment bass[] = {
    SEG(330, 560, 0, SINE, 70, 0),
    SEG(294, 560, 0, SINE, 70, 0),
    SEG(392, 560, 0, SINE, 70, 0)
};

static const Segment shot1[] = {
    SEG(2200, 105, -85, SQUARE, 240, 1)
};

static const Segment shot2[] = {
    SEG(1500, 125, -45, TRIANGLE, 250, 1)
};

static const Segment hit[] = {
    SEG( 980, 65, -55, SQUARE, 220, 2),
    SEG(1200, 85, -35, NOISE,  180, 2)
};

static const Segment explosion[] = {
    SEG(2200, 110, -40, NOISE, 255, 1),
    SEG(1200, 220, -12, NOISE, 170, 1),
    SEG( 650, 100,   0, NOISE,  55, 1)
};

static const Segment countdown[] = {
    SEG(880, 100, 0, TRIANGLE, 200, 1)
};

static const Segment timeout[] = {
    SEG(523, 150, 0, TRIANGLE, 220, 0),
    SEG(392, 150, 0, TRIANGLE, 220, 0),
    SEG(440, 350, 0, TRIANGLE, 220, 1)
};

static const Segment victory[] = {
    SEG( 523, 120, 0, TRIANGLE, 220, 0),
    SEG( 659, 120, 0, TRIANGLE, 220, 0),
    SEG( 784, 120, 0, TRIANGLE, 220, 0),
    SEG(1047, 350, 0, TRIANGLE, 220, 1)
};

static const Segment start[] = {
    SEG(440, 100, 0, SQUARE, 180, 1),
    SEG(660, 100, 0, SQUARE, 180, 1),
    SEG(880, 180, 0, SQUARE, 180, 1)
};

static const struct {
    const Segment *seq;
    uint8_t size, priority;
} effects[] = {
    {shot1,     COUNT(shot1),     1},
    {shot2,     COUNT(shot2),     1},
    {hit,       COUNT(hit),       2},
    {explosion, COUNT(explosion), 3},
    {countdown, COUNT(countdown), 2},
    {timeout,   COUNT(timeout),   4},
    {victory,   COUNT(victory),   4},
    {start,     COUNT(start),     3}
};


static Voice voice[VOICES];
static Segment tones[2];
static uint8_t master = AUDIO_DEFAULT_MASTER_VOLUME,
               music = AUDIO_DEFAULT_MUSIC_VOLUME,
               sfx = AUDIO_DEFAULT_EFFECT_VOLUME;
static uint8_t music_gain, effect_gain;
static bool muted, initialized;


/* Foreground state changes exclude the sampling interrupt. */
static uint16_t lock(void)
{
#ifdef AUDIO_HOST_TEST
    return 0;
#else
    uint16_t old = IEC0bits.T3IE;
    IEC0bits.T3IE = 0;
    __asm__ volatile ("" ::: "memory");
    return old;
#endif
}

/* Restore the previous Timer3 enable state, rather than unconditionally enabling it. */
static void unlock(uint16_t old)
{
#ifndef AUDIO_HOST_TEST
    __asm__ volatile ("" ::: "memory");
    IEC0bits.T3IE = old;
#else
    (void)old;
#endif
}


/* Combine master and group volume into Q7 gains outside the mixer. */
static void update_gains(void)
{
    music_gain = (uint8_t)(((uint32_t)master * music * 128UL + 5000UL) / 10000UL);
    effect_gain = (uint8_t)(((uint32_t)master * sfx * 128UL + 5000UL) / 10000UL);
}

/* Start the current segment at phase zero and cache envelope/sweep parameters. */
static void load(Voice *v)
{
    const Segment *s = &v->seq[v->index];

    v->phase = 0;
    v->step = s->step;
    v->left = s->count;
    v->elapsed = 0;
    v->envelope = s->gain;
    v->wave = s->wave;
    v->sweep = s->sweep;
    v->decay = s->decay;
}

/* Assign a sequence to a voice; distinct nonzero LFSR seeds decorrelate effects. */
static void begin(Voice *v, const Segment *seq, uint8_t size,
                  uint8_t priority, uint8_t loop)
{
    v->seq = seq;
    v->size = size;
    v->index = 0;
    v->priority = priority;
    v->loop = loop;
    v->active = 1;
    v->noise = (v == &voice[EFFECT_B]) ? 0xBEEFu : 0xACE1u;
    load(v);
}


/* Render one voice; update slow envelope and sweep every 16 samples. */
static int16_t oscillator(Voice *v)
{
    int16_t raw;
    uint16_t p, amp;

    if (!v->active)
        return 0;

    p = v->phase;
    v->phase = (uint16_t)(p + v->step);

    switch (v->wave) {
    case NOISE:
        if (v->phase < p)
            v->noise = (uint16_t)((v->noise >> 1) ^ ((v->noise & 1u) ? 0xB400u : 0u));
        raw = (v->noise & 1u) ? 127 : -127;
        break;
    case SINE:
        raw = sine[p >> 11];
        break;
    case SQUARE:
        raw = (p & 0x8000u) ? 127 : -127;
        break;
    default: {
        uint16_t x = p >> 7;
        raw = (int16_t)(x < 256u ? x : 511u - x) - 128;
        break;
    }
    }

    /* 32-sample attack/release ramps reduce abrupt segment-boundary clicks. */
    amp = v->envelope;
    if (v->elapsed < 32u)
        amp = (amp * v->elapsed) >> 5;
    if (v->left < 32u)
        amp = (amp * v->left) >> 5;

    raw = (int16_t)((raw * (int16_t)amp) / 256);
    ++v->elapsed;

    if ((v->elapsed & 15u) == 0u) {
        if (v->sweep != 0) {
            int32_t step = (int32_t)v->step + v->sweep;
            if (step < STEP(70))
                step = STEP(70);
            if (step > STEP(4500))
                step = STEP(4500);
            v->step = (uint16_t)step;
        }
        if (v->decay != 0)
            v->envelope = v->envelope > v->decay ? v->envelope - v->decay : 0;
    }

    if (--v->left == 0u) {
        if (++v->index == v->size) {
            if (v->loop)
                v->index = 0;
            else
                v->active = 0;
        }
        if (v->active)
            load(v);
    }

    return raw;
}


/* Q7 music trim: +5.8 dB solo. While effects play, leave headroom for
 * their transients. Slew over samples to avoid abrupt volume changes. */
#define MUSIC_SOLO_Q7 250
#define MUSIC_UNDER_FX_Q7 104
static int16_t music_trim = MUSIC_SOLO_Q7;

/* Preserve the low-level mix. Above 100 counts, compress the excess d
 * to 27*d/(27+d), rounded to the nearest count. The curve is symmetric
 * and approaches the PWM limit gradually. With the current voices the
 * numerator fits in 16 bits. Only peaks take the division path. */
static int16_t limit_peak(int16_t value)
{
    uint16_t excess, divisor, increment;
    int16_t output;

    if (value >= -100 && value <= 100)
        return value;

    excess = (uint16_t)(value < 0 ? -value : value) - 100u;
    divisor = 27u + excess;
    increment = (27u * excess + (divisor >> 1)) / divisor;
    output = (int16_t)(100u + increment);
    return value < 0 ? -output : output;
}

/* Render four voices, then combine the two independently scaled groups. */
static void demo_tick(void);
static uint8_t sample(void)
{
    demo_tick();
    int16_t target = (effect_gain && (voice[EFFECT_A].active || voice[EFFECT_B].active))
                   ? MUSIC_UNDER_FX_Q7 : MUSIC_SOLO_Q7;
    int16_t m = oscillator(&voice[MELODY]);
    int16_t a = oscillator(&voice[EFFECT_A]);
    int16_t b = oscillator(&voice[EFFECT_B]);
    int16_t bass_sample = oscillator(&voice[BASS]);
    int16_t y;

    /* Advance every oscillator even when muted; only suppress the output. */
    if (muted)
        return 128u;

    /* Fast attack (~3 ms), slower recovery (~12 ms) at 12.5 kHz. */
    if (music_trim > target) {
        music_trim -= 4;
        if (music_trim < target)
            music_trim = target;
    } else if (music_trim < target) {
        ++music_trim;
    }

    int16_t music_sample = ((m + bass_sample) * (int16_t)music_gain) / 128;
    y = (int16_t)(((int32_t)music_sample * music_trim) / 128)
      + ((a + b) * (int16_t)effect_gain) / 128;

    return (uint8_t)(128 + limit_peak(y));
}


#ifndef AUDIO_HOST_TEST
/* auto_psv permits const-table access. Clear the flag on entry so a new flag
 * at exit can reveal an overrun during instrumented tests. Measure on hardware. */
void __attribute__((interrupt, auto_psv)) _T3Interrupt(void)
{
    IFS0bits.T3IF = 0;
    __asm__ volatile ("" ::: "memory");
    OC1RS = sample();
    __asm__ volatile ("" ::: "memory");
}
#else
uint8_t audio_test_sample(void)
{
    return sample();
}
#endif


/* Configure exclusive audio resources after board clock/PPS initialization.
 * Unsupported FCY returns false without changing the current playback state. */
bool audio_init(uint32_t hz)
{
    if (hz != 16000000UL)
        return false;

#ifndef AUDIO_HOST_TEST
    IEC0bits.T3IE = 0;
    IEC0bits.T2IE = 0;
    IEC0bits.OC1IE = 0;
    T2CON = 0;
    T3CON = 0;
    OC1CON = 0;

    TMR2 = 0;
    PR2 = 255;
    OC1R = 128;
    OC1RS = 128;
    OC1CONbits.OCTSEL = 0;
    OC1CONbits.OCM = 6;
    IFS0bits.T2IF = 0;
    IFS0bits.OC1IF = 0;

    TMR3 = 0;
    PR3 = 1279;
    IFS0bits.T3IF = 0;
    IPC2bits.T3IP = 3;
#endif

    memset(voice, 0, sizeof voice);
    music_trim = MUSIC_SOLO_Q7;
    master = AUDIO_DEFAULT_MASTER_VOLUME;
    music = AUDIO_DEFAULT_MUSIC_VOLUME;
    sfx = AUDIO_DEFAULT_EFFECT_VOLUME;
    muted = false;
    update_gains();
    initialized = true;

#ifndef AUDIO_HOST_TEST
    T2CONbits.TON = 1;
    T3CONbits.TON = 1;
    IEC0bits.T3IE = 1;
#endif

    return true;
}

/* Clear every voice under lock, preserving gain and mute settings. */
void audio_reset(void)
{
    uint16_t k = lock();
    memset(voice, 0, sizeof voice);
    music_trim = MUSIC_SOLO_Q7;
    unlock(k);
}


/* Restart both music voices together. Unknown tracks are ignored. */
void audio_start_music(AudioTrack track)
{
    uint16_t k;

    if (!initialized || track != AUDIO_TRACK_BATTLE)
        return;

    k = lock();
    begin(&voice[MELODY], battle, COUNT(battle), 0, 1);
    begin(&voice[BASS], bass, COUNT(bass), 0, 1);
    unlock(k);
}

/* Stop melody and bass only; active sound effects continue. */
void audio_stop_music(void)
{
    uint16_t k = lock();
    voice[MELODY].active = 0;
    voice[BASS].active = 0;
    unlock(k);
}


/* Use a free effect slot first. Otherwise steal the lower priority slot only
 * for an equal/higher priority request; ties choose EFFECT_A. No queue is kept. */
static int choose(uint8_t priority)
{
    int i;

    if (!voice[EFFECT_A].active)
        return EFFECT_A;
    if (!voice[EFFECT_B].active)
        return EFFECT_B;

    i = voice[EFFECT_A].priority <= voice[EFFECT_B].priority ? EFFECT_A : EFFECT_B;
    return priority >= voice[i].priority ? i : -1;
}

/* Validate the event and atomically allocate/start its priority-ranked sequence. */
bool audio_play_effect(AudioEffect e)
{
    int i;
    uint16_t k;

    if (!initialized || (unsigned)e >= AUDIO_EFFECT_COUNT)
        return false;

    k = lock();
    i = choose(effects[e].priority);
    if (i >= 0)
        begin(&voice[i], effects[e].seq, effects[e].size, effects[e].priority, 0);
    unlock(k);
    return i >= 0;
}

/* Build a test tone outside the critical section; copy it into persistent
 * storage before starting playback. Priority 4 competes with end-of-game effects. */
bool audio_play_tone(uint16_t hz, uint16_t duration)
{
    int i;
    uint16_t k;
    Segment tone;

    if (!initialized || hz < 100 || hz > 3000 || !duration || duration > 5000)
        return false;

    tone = (Segment){STEP(hz), MS(duration), 0, SINE, 240, 0};
    k = lock();
    i = choose(4);
    if (i >= 0) {
        Segment *s = &tones[i - EFFECT_A];
        *s = tone;
        begin(&voice[i], s, 1, 4, 0);
    }
    unlock(k);
    return i >= 0;
}


/* Clamp the uint8_t percentage domain 0..255 to the supported range 0..100. */
static uint8_t clamp_volume(uint8_t p)
{
    return p > 100 ? 100 : p;
}

/* Update master volume and cached combined gains atomically. */
void audio_set_master_volume(uint8_t p)
{
    uint16_t k = lock();
    master = clamp_volume(p);
    update_gains();
    unlock(k);
}

/* Update the melody/bass group gain without restarting playback. */
void audio_set_music_volume(uint8_t p)
{
    uint16_t k = lock();
    music = clamp_volume(p);
    update_gains();
    unlock(k);
}

/* Update the effect group gain without restarting playback. */
void audio_set_effect_volume(uint8_t p)
{
    uint16_t k = lock();
    sfx = clamp_volume(p);
    update_gains();
    unlock(k);
}

/* Mute output only; oscillators continue so unmuting preserves elapsed time. */
void audio_set_mute(bool m)
{
    uint16_t k = lock();
    muted = m;
    unlock(k);
}

/* Take a consistent snapshot of active voices, including muted voices. */
bool audio_is_playing(void)
{
    uint16_t k = lock();
    bool result = voice[MELODY].active || voice[EFFECT_A].active ||
                  voice[EFFECT_B].active || voice[BASS].active;
    unlock(k);
    return result;
}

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
