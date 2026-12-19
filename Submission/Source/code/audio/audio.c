/**
 * @file audio.c
 * @brief Synthesize four voices and drive OC1 on the PIC24FJ64GA002.
 *
 * @author Justin Xu
 * @date 2026-12-18
 *
 * Student ID: 6069582
 * EE 2361, Fall 2026, Final Project
 *
 * The team tested the hardware, selected the timers and tuned the levels.
 * Justin Xu wrote the original timer setup and playback controls.
 * OpenAI Codex assisted with synthesis, refactoring and comments.
 *
 * Reference: Microchip PIC24FJ64GA002 data sheet, DS39881E.
 *
 * The foreground assigns sequences to voices. Each Timer3 tick advances
 * all four voices, mixes the two groups and writes one duty code to OC1.
 * Timer2 repeats that code for five PWM periods.
 */

#include "audio.h"
#include <string.h>

#ifndef AUDIO_HOST_TEST
#include <xc.h>
#endif


/* Both timers run from the instruction clock with a 1:1 prescaler. */
#define INSTRUCTION_HZ     16000000UL
#define SAMPLE_HZ             12500UL
#define PWM_PERIOD              256u
#define PWM_SILENCE             128u
#define OC_PWM_MODE               6u
#define SAMPLE_PRIORITY           3u

/* Keep both oscillator helpers inline on the PIC24 at -O1. */
#ifdef AUDIO_HOST_TEST
#define VOICE_INLINE static inline
#else
#define VOICE_INLINE static inline __attribute__((always_inline))
#endif

/* A full oscillator cycle spans all 16 bits of the phase accumulator. */
#define PHASE_CYCLE           65536UL
#define PHASE_HALF           0x8000u
#define SINE_INDEX_SHIFT         11u
#define TRIANGLE_INDEX_SHIFT      7u
#define TRIANGLE_HALF           256u
#define TRIANGLE_LAST           511u
#define TRIANGLE_CENTER         128
#define WAVE_PEAK               127
#define NOISE_FEEDBACK       0xB400u
#define NOISE_SEED_A         0xACE1u
#define NOISE_SEED_B         0xBEEFu

/* The control interval must be a power of two for the sample mask. */
#define CONTROL_SAMPLES          16u
#define RAMP_SHIFT                5u
#define RAMP_SAMPLES             (1u << RAMP_SHIFT)
#define ENVELOPE_SCALE          256
#define SWEEP_MIN_HZ             70u
#define SWEEP_MAX_HZ           4500u

/* The longest legal tone uses 62500 samples and fits in uint16_t. */
#define TONE_MIN_HZ             100u
#define TONE_MAX_HZ            3000u
#define TONE_MAX_MS            5000u
#define TONE_GAIN               240u
#define TONE_PRIORITY             4u

/* Q7 gains use 128 for unity. Keep headroom for effects during music. */
#define MAX_PERCENT             100u
#define PERCENT_PRODUCT         (100UL * MAX_PERCENT)
#define Q7_UNITY                128
#define MUSIC_SOLO_Q7           250
#define MUSIC_UNDER_FX_Q7       104
#define DUCK_STEP_Q7              4
#define LIMIT_THRESHOLD         100
#define LIMIT_HEADROOM          (PWM_SILENCE - 1u - LIMIT_THRESHOLD)

/* Round pitch to the nearest phase step. Truncate fractional samples. */
#define STEP(hz) \
    ((uint16_t)(((uint32_t)(hz) * PHASE_CYCLE + SAMPLE_HZ / 2) / SAMPLE_HZ))
#define MS(ms)       ((uint16_t)((uint32_t)(ms) * SAMPLE_HZ / 1000UL))
#define COUNT(array) ((uint8_t)(sizeof(array) / sizeof((array)[0])))
#define SEG(hz, ms, sweep, wave, gain, decay) \
    { STEP(hz), MS(ms), sweep, wave, gain, decay }


/* Waveform and voice indices. Keep both effect slots adjacent. */
enum { SQUARE, TRIANGLE, NOISE, SINE };
enum { MELODY, EFFECT_A, EFFECT_B, BASS, VOICES };

/* A segment holds one note, rest or noise burst. */
typedef struct {
    uint16_t step;     /* Phase increment per sample. */
    uint16_t count;    /* Duration in samples, at least one. */
    int16_t  sweep;    /* Signed step change per control interval. */
    uint8_t  wave;     /* Oscillator waveform. */
    uint8_t  gain;     /* Initial envelope, 0 to 255. */
    uint8_t  decay;    /* Envelope drop per control interval. */
} Segment;

/* A voice caches the current segment and its playback position. */
typedef struct {
    const Segment *seq;  /* Static score or tone stored in this slot. */
    uint16_t phase;      /* Current position within one cycle. */
    uint16_t step;       /* Current pitch in phase units per sample. */
    uint16_t left;       /* Samples remaining in this segment. */
    uint16_t elapsed;    /* Samples rendered in this segment. */
    uint16_t noise;      /* Nonzero shift register for noise. */
    int16_t  sweep;      /* Pitch change per control interval. */
    uint8_t  envelope;   /* Current amplitude before edge ramps. */
    uint8_t  wave;       /* Waveform of this segment. */
    uint8_t  decay;      /* Amplitude drop per control interval. */
    uint8_t  index;      /* Current segment in the sequence. */
    uint8_t  size;       /* Number of segments in the sequence. */
    uint8_t  priority;   /* Higher values protect an effect slot. */
    uint8_t  loop;       /* Repeat after the last segment. */
    uint8_t  active;     /* Advance this voice on each sample. */
} Voice;


/* The upper five phase bits select one of 32 signed sine samples. */
static const int8_t sine[32] = {
       0,   25,   49,   71,   90,  106,  117,  125,
     127,  125,  117,  106,   90,   71,   49,   25,
       0,  -25,  -49,  -71,  -90, -106, -117, -125,
    -127, -125, -117, -106,  -90,  -71,  -49,  -25
};


/* One loop pairs twelve melody steps with three bass notes.
 * SEG fields are Hz, ms, sweep, waveform, starting gain and decay. */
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


/* One-shot effects share the same segment format as the score. */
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

/* Table order matches AudioEffect. Larger priorities win a busy slot. */
static const struct {
    const Segment *seq;  /* First segment of this effect. */
    uint8_t size;        /* Number of segments to play. */
    uint8_t priority;    /* Replacement priority, 1 through 4. */
} effects[] = {
    { shot1,     COUNT(shot1),     1 },
    { shot2,     COUNT(shot2),     1 },
    { hit,       COUNT(hit),       2 },
    { explosion, COUNT(explosion), 3 },
    { countdown, COUNT(countdown), 2 },
    { timeout,   COUNT(timeout),   4 },
    { victory,   COUNT(victory),   4 },
    { start,     COUNT(start),     3 }
};


/* Timer3 advances the melody, two effect slots and bass independently. */
static Voice voice[VOICES];

/* Each slot keeps its tone alive after audio_play_tone() returns. */
static Segment tones[EFFECT_B - EFFECT_A + 1];

/* User levels are percentages. The mixer uses precomputed Q7 gains. */
static uint8_t master = AUDIO_DEFAULT_MASTER_VOLUME;
static uint8_t music = AUDIO_DEFAULT_MUSIC_VOLUME;
static uint8_t sfx = AUDIO_DEFAULT_EFFECT_VOLUME;
static uint8_t music_gain;
static uint8_t effect_gain;

/* Muting preserves playback. Initialization enables new requests. */
static bool muted;
static bool initialized;


/* Mask Timer3. Return its enable bit for unlock(), or zero on a host. */
static uint16_t lock(void)
{
#ifdef AUDIO_HOST_TEST
    return 0;
#else
    uint16_t enabled = IEC0bits.T3IE;  /* Timer3 state on entry. */

    /* Keep shared state accesses inside the interrupt mask. */
    IEC0bits.T3IE = 0;
    __asm__ volatile ("" ::: "memory");
    return enabled;
#endif
}

/* Restore the saved enable bit after all shared writes are visible. */
static void unlock(uint16_t enabled)
{
#ifndef AUDIO_HOST_TEST
    __asm__ volatile ("" ::: "memory");
    IEC0bits.T3IE = enabled;
#else
    (void)enabled;
#endif
}

/* Combine each group with the master level outside the sample interrupt. */
static void update_gains(void)
{
    /* Two percentages give a scale of 10000. Round to the nearest Q7 unit. */
    music_gain = (uint8_t)(((uint32_t)master * music * Q7_UNITY
                            + PERCENT_PRODUCT / 2) / PERCENT_PRODUCT);
    effect_gain = (uint8_t)(((uint32_t)master * sfx * Q7_UNITY
                             + PERCENT_PRODUCT / 2) / PERCENT_PRODUCT);
}


/* Load the current segment into the voice. Reset phase but preserve noise. */
static void load_segment(Voice *channel)
{
    /* The selected segment holds the initial pitch, gain and duration. */
    const Segment *segment = &channel->seq[channel->index];

    channel->phase = 0;
    channel->step = segment->step;
    channel->left = segment->count;
    channel->elapsed = 0;
    channel->envelope = segment->gain;
    channel->wave = segment->wave;
    channel->sweep = segment->sweep;
    channel->decay = segment->decay;
}

/* Play size segments from seq on channel. The sequence must stay valid.
 * Priority controls replacement. A nonzero loop repeats the sequence. */
static void begin(Voice *channel, const Segment *seq, uint8_t size,
                  uint8_t priority, uint8_t loop)
{
    channel->seq = seq;
    channel->size = size;
    channel->index = 0;
    channel->priority = priority;
    channel->loop = loop;
    channel->active = 1;

    /* Different seeds keep simultaneous noise bursts from matching. */
    channel->noise = channel == &voice[EFFECT_B] ? NOISE_SEED_B : NOISE_SEED_A;
    load_segment(channel);
}


/* Advance the voice by one phase step and return a signed waveform sample. */
VOICE_INLINE int16_t waveform(Voice *channel)
{
    uint16_t phase = channel->phase;  /* Phase before the possible wrap. */
    int16_t raw;                     /* Waveform before amplitude scaling. */

    channel->phase = (uint16_t)(phase + channel->step);

    switch (channel->wave) {
    case NOISE:
        /* Advance the shift register once per cycle to set the noise rate. */
        if (channel->phase < phase) {
            channel->noise = (uint16_t)((channel->noise >> 1)
                           ^ ((channel->noise & 1u) ? NOISE_FEEDBACK : 0u));
        }
        raw = (channel->noise & 1u) ? WAVE_PEAK : -WAVE_PEAK;
        break;

    case SINE:
        raw = sine[phase >> SINE_INDEX_SHIFT];
        break;

    case SQUARE:
        raw = (phase & PHASE_HALF) ? WAVE_PEAK : -WAVE_PEAK;
        break;

    case TRIANGLE:
    default: {
        /* Fold a 9-bit ramp about its midpoint, then center it at zero. */
        uint16_t ramp = phase >> TRIANGLE_INDEX_SHIFT;  /* Range 0 to 511. */

        raw = (int16_t)(ramp < TRIANGLE_HALF ? ramp : TRIANGLE_LAST - ramp)
            - TRIANGLE_CENTER;
        break;
    }
    }

    return raw;
}

/* Update this voice every 16 samples (1.28 ms) for pitch sweep and decay. */
VOICE_INLINE void update_pitch_and_gain(Voice *channel)
{
    if (channel->sweep != 0) {
        /* Keep the next phase step signed until it is clamped. */
        int32_t step = (int32_t)channel->step + channel->sweep;

        if (step < STEP(SWEEP_MIN_HZ)) {
            step = STEP(SWEEP_MIN_HZ);
        }
        if (step > STEP(SWEEP_MAX_HZ)) {
            step = STEP(SWEEP_MAX_HZ);
        }
        channel->step = (uint16_t)step;
    }

    /* Saturate at silence when the last decrement exceeds the envelope. */
    if (channel->decay != 0) {
        channel->envelope = channel->envelope > channel->decay
                          ? channel->envelope - channel->decay : 0;
    }
}

/* Advance the voice by one sample and return its signed contribution.
 * An idle voice returns zero without changing state. */
static int16_t oscillator(Voice *channel)
{
    int16_t raw;         /* Current signed waveform sample. */
    uint16_t amplitude;  /* Envelope after the attack and release ramps. */

    if (!channel->active) {
        return 0;
    }

    /* Short ramps soften clicks where the phase resets between notes. */
    raw = waveform(channel);
    amplitude = channel->envelope;
    if (channel->elapsed < RAMP_SAMPLES) {
        amplitude = (amplitude * channel->elapsed) >> RAMP_SHIFT;
    }
    if (channel->left < RAMP_SAMPLES) {
        amplitude = (amplitude * channel->left) >> RAMP_SHIFT;
    }

    raw = (int16_t)((raw * (int16_t)amplitude) / ENVELOPE_SCALE);
    ++channel->elapsed;

    /* Pitch and gain change less often than the waveform. */
    if ((channel->elapsed & (CONTROL_SAMPLES - 1u)) == 0u) {
        update_pitch_and_gain(channel);
    }

    /* Finish this sample before advancing, looping or releasing the slot. */
    if (--channel->left == 0u) {
        if (++channel->index == channel->size) {
            if (channel->loop) {
                channel->index = 0;
            } else {
                channel->active = 0;
            }
        }

        if (channel->active) {
            load_segment(channel);
        }
    }

    return raw;
}


/* Current music gain in Q7 units, independent of the user's volume. */
static int16_t music_trim = MUSIC_SOLO_Q7;

/* Limit the signed mix to the PWM range. Compress peaks above 100 counts.
 * For excess d, add 27*d/(27+d) to the threshold. Apply the sign last. */
static int16_t limit_peak(int16_t value)
{
    uint16_t excess;     /* Magnitude above the threshold. */
    uint16_t divisor;    /* Curve denominator, also used for rounding. */
    uint16_t increment;  /* Compressed excess in PWM counts. */
    int16_t output;      /* Limited magnitude before restoring the sign. */

    /* Most samples stay in the linear range and skip the division. */
    if (value >= -LIMIT_THRESHOLD && value <= LIMIT_THRESHOLD) {
        return value;
    }

    excess = (uint16_t)(value < 0 ? -value : value) - LIMIT_THRESHOLD;
    divisor = LIMIT_HEADROOM + excess;
    increment = (LIMIT_HEADROOM * excess + (divisor >> 1)) / divisor;
    output = (int16_t)(LIMIT_THRESHOLD + increment);

    return value < 0 ? -output : output;
}

/* Mix four voices into one 8-bit duty code for the next five PWM periods. */
static uint8_t sample(void)
{
    /* Select the target music gain in Q7 before either effect can end. */
    int16_t target = (effect_gain && (voice[EFFECT_A].active ||
                                      voice[EFFECT_B].active))
                   ? MUSIC_UNDER_FX_Q7 : MUSIC_SOLO_Q7;

    /* Advance all voices before checking mute to preserve playback time. */
    int16_t melody = oscillator(&voice[MELODY]);      /* Lead before gain. */
    int16_t effect_a = oscillator(&voice[EFFECT_A]);  /* Slot A before gain. */
    int16_t effect_b = oscillator(&voice[EFFECT_B]);  /* Slot B before gain. */
    int16_t bass_sample = oscillator(&voice[BASS]);   /* Bass before gain. */
    int16_t music_sample;  /* Music after user gain, before automatic trim. */
    int16_t mix;           /* Signed sum before peak limiting. */

    if (muted) {
        return PWM_SILENCE;
    }

    /* Lower the music in about 3 ms and restore it in about 12 ms. */
    if (music_trim > target) {
        music_trim -= DUCK_STEP_Q7;
        if (music_trim < target) {
            music_trim = target;
        }
    } else if (music_trim < target) {
        ++music_trim;
    }

    /* Keep the two Q7 divisions separate to preserve integer rounding. */
    music_sample = ((melody + bass_sample) * (int16_t)music_gain) / Q7_UNITY;
    mix = (int16_t)(((int32_t)music_sample * music_trim) / Q7_UNITY)
        + ((effect_a + effect_b) * (int16_t)effect_gain) / Q7_UNITY;

    return (uint8_t)((int16_t)PWM_SILENCE + limit_peak(mix));
}


#ifndef AUDIO_HOST_TEST
/* Write the next OC1 duty code every 80 us.
 * auto_psv lets the Timer3 interrupt read the score from program memory. */
void __attribute__((interrupt, auto_psv)) _T3Interrupt(void)
{
    /* Clear early so a second tick remains pending if mixing runs late. */
    IFS0bits.T3IF = 0;
    __asm__ volatile ("" ::: "memory");
    OC1RS = sample();
    __asm__ volatile ("" ::: "memory");
}
#else
/* Advance one 80 us interval and return the duty code for a host test. */
uint8_t audio_test_sample(void)
{
    return sample();
}
#endif


/* Start PWM and sampling at a 16 MHz instruction clock and return true.
 * Return false without changing playback for any other frequency. */
bool audio_init(uint32_t instruction_hz)
{
    if (instruction_hz != INSTRUCTION_HZ) {
        return false;
    }

#ifndef AUDIO_HOST_TEST
    /* Stop both timers while the peripheral settings and voices change. */
    IEC0bits.T3IE = 0;
    IEC0bits.T2IE = 0;
    IEC0bits.OC1IE = 0;
    T2CON = 0;
    T3CON = 0;
    OC1CON = 0;

    /* Timer2 drives OC1. Prime both duty registers at 50% for silence. */
    TMR2 = 0;
    PR2 = PWM_PERIOD - 1u;
    OC1R = PWM_SILENCE;
    OC1RS = PWM_SILENCE;
    OC1CONbits.OCTSEL = 0;
    OC1CONbits.OCM = OC_PWM_MODE;
    IFS0bits.T2IF = 0;
    IFS0bits.OC1IF = 0;

    /* Each Timer3 period spans 1280 instruction cycles, including zero. */
    TMR3 = 0;
    PR3 = INSTRUCTION_HZ / SAMPLE_HZ - 1u;
    IFS0bits.T3IF = 0;
    IPC2bits.T3IP = SAMPLE_PRIORITY;
#endif

    /* A fresh start restores the default mix and clears mute. */
    memset(voice, 0, sizeof voice);
    music_trim = MUSIC_SOLO_Q7;
    master = AUDIO_DEFAULT_MASTER_VOLUME;
    music = AUDIO_DEFAULT_MUSIC_VOLUME;
    sfx = AUDIO_DEFAULT_EFFECT_VOLUME;
    muted = false;
    update_gains();
    initialized = true;

#ifndef AUDIO_HOST_TEST
    /* Enable sampling only after the PWM carrier has started. */
    T2CONbits.TON = 1;
    T3CONbits.TON = 1;
    IEC0bits.T3IE = 1;
#endif

    return true;
}

/* Stop all voices in one update. Keep user levels and mute unchanged. */
void audio_reset(void)
{
    uint16_t saved_irq = lock();  /* Timer3 enable bit before the update. */

    memset(voice, 0, sizeof voice);
    music_trim = MUSIC_SOLO_Q7;

    unlock(saved_irq);
}


/* Start melody and bass on the same tick. Ignore unknown tracks. */
void audio_start_music(AudioTrack track)
{
    uint16_t saved_irq;  /* Timer3 enable bit before the update. */

    if (!initialized || track != AUDIO_TRACK_BATTLE) {
        return;
    }

    saved_irq = lock();
    begin(&voice[MELODY], battle, COUNT(battle), 0, 1);
    begin(&voice[BASS], bass, COUNT(bass), 0, 1);
    unlock(saved_irq);
}

/* Release both music voices while any active effects finish. */
void audio_stop_music(void)
{
    uint16_t saved_irq = lock();  /* Timer3 enable bit before the update. */

    voice[MELODY].active = 0;
    voice[BASS].active = 0;

    unlock(saved_irq);
}


/* With Timer3 masked, return a free or replaceable slot for this priority.
 * Return -1 if both active effects outrank the request. */
static int choose_slot(uint8_t priority)
{
    int slot;  /* Replacement candidate when both slots are in use. */

    if (!voice[EFFECT_A].active) {
        return EFFECT_A;
    }
    if (!voice[EFFECT_B].active) {
        return EFFECT_B;
    }

    /* Prefer slot A when both active sounds have the same priority. */
    slot = voice[EFFECT_A].priority <= voice[EFFECT_B].priority
         ? EFFECT_A : EFFECT_B;

    return priority >= voice[slot].priority ? slot : -1;
}

/* Validate the effect ID before indexing the table. Return true on start. */
bool audio_play_effect(AudioEffect effect)
{
    int slot;            /* Selected voice, or -1 if the request loses. */
    uint16_t saved_irq;  /* Timer3 enable bit before the update. */

    if (!initialized || (unsigned)effect >= AUDIO_EFFECT_COUNT) {
        return false;
    }

    /* Keep slot selection and assignment in one critical section. */
    saved_irq = lock();
    slot = choose_slot(effects[effect].priority);
    if (slot >= 0) {
        begin(&voice[slot], effects[effect].seq, effects[effect].size,
              effects[effect].priority, 0);
    }
    unlock(saved_irq);

    return slot >= 0;
}

/* Request a sine tone in Hz and ms. Return true if a slot starts it. */
bool audio_play_tone(uint16_t hz, uint16_t duration_ms)
{
    int slot;            /* Selected effect voice, or -1 on rejection. */
    uint16_t saved_irq;  /* Timer3 enable bit before the update. */
    Segment tone;        /* Temporary note built before masking Timer3. */

    if (!initialized || hz < TONE_MIN_HZ || hz > TONE_MAX_HZ
        || duration_ms == 0u || duration_ms > TONE_MAX_MS) {
        return false;
    }

    /* Keep the frequency and duration divisions out of the lock. */
    tone = (Segment)SEG(hz, duration_ms, 0, SINE, TONE_GAIN, 0);

    saved_irq = lock();
    slot = choose_slot(TONE_PRIORITY);
    if (slot >= 0) {
        /* Keep the note in its slot so Timer3 can read it after return. */
        Segment *stored = &tones[slot - EFFECT_A];

        *stored = tone;
        begin(&voice[slot], stored, 1, TONE_PRIORITY, 0);
    }
    unlock(saved_irq);

    return slot >= 0;
}


/* Return a percentage in the supported range of 0 to 100. */
static uint8_t clamp_volume(uint8_t percent)
{
    return percent > MAX_PERCENT ? MAX_PERCENT : percent;
}

/* Apply the master percentage to both groups on the same sample. */
void audio_set_master_volume(uint8_t percent)
{
    uint16_t saved_irq = lock();  /* Timer3 enable bit before the update. */

    master = clamp_volume(percent);
    update_gains();

    unlock(saved_irq);
}

/* Change the music percentage without moving the playback position. */
void audio_set_music_volume(uint8_t percent)
{
    uint16_t saved_irq = lock();  /* Timer3 enable bit before the update. */

    music = clamp_volume(percent);
    update_gains();

    unlock(saved_irq);
}

/* Apply the effect percentage to both slots, including diagnostic tones. */
void audio_set_effect_volume(uint8_t percent)
{
    uint16_t saved_irq = lock();  /* Timer3 enable bit before the update. */

    sfx = clamp_volume(percent);
    update_gains();

    unlock(saved_irq);
}

/* When mute is true, the mixer advances voices but emits the midpoint. */
void audio_set_mute(bool mute)
{
    uint16_t saved_irq = lock();  /* Timer3 enable bit before the update. */

    muted = mute;

    unlock(saved_irq);
}

/* Return true if any voice is active, including rests and muted voices. */
bool audio_is_playing(void)
{
    uint16_t saved_irq = lock();  /* Timer3 enable bit before the update. */

    /* Capture all four activity flags before Timer3 can release a voice. */
    bool playing = voice[MELODY].active || voice[EFFECT_A].active
                || voice[EFFECT_B].active || voice[BASS].active;

    unlock(saved_irq);
    return playing;
}
