/**
 * @file main.c
 * @brief Board startup, foreground scheduling and audio dispatch.
 *
 * @details Owns startup, calibration, audio event dispatch and rematch transitions.
 * The display can call service_game() while a transfer is in progress.
 * Only the outer loop may start a draw.
 *
 * @note Developed with OpenAI Codex assistance. See docs/contributions.md.
 */
#include "game.h"
#include "../board/board.h"
#include <string.h>
#include "view.h"
#include "../drivers/spi.h"
#include "../display/st7796.h"
#include "../display/renderer.h"
#include "../audio/audio.h"

#define GAME_REMATCH_DELAY_MS 1000u /**< Minimum time to read a visible result. */
#define GAME_COUNTDOWN_SECONDS 3u   /**< Play cues during the final seconds. */

static JoystickState sticks;
static JoystickConfig config;
static JoystickPlayerInput sample[2];
static Input input[2];
Game match;
static bool sound_ready;

/**
 * @brief Advance the game and dispatch audio from changes in event counters.
 * @param[in] now Current board tick in milliseconds.
 * @details A terminal cue takes priority. The game continues if audio is unavailable.
 */
static void advance_match(uint16_t now)
{
    unsigned shot0 = match.accepted[0], shot1 = match.accepted[1];
    unsigned hit0 = match.hits[0], hit1 = match.hits[1];
    unsigned clashes = match.clashes;
    uint16_t seconds = match.seconds;

    if (match.result != PLAY)
        return;
    game_update(&match, now, input);
    if (!sound_ready)
        return;

    /* A terminal cue takes precedence over all other events in this step.
     * PEACE includes both timeout and simultaneous elimination. */
    if (match.result != PLAY)
    {
        audio_reset();
        if (match.seconds == 0u)
            (void)audio_play_effect(AUDIO_TIMEOUT);
        else if (match.result == PEACE)
            (void)audio_play_effect(AUDIO_EXPLOSION);
        else
            (void)audio_play_effect(AUDIO_VICTORY);
        return;
    }

    /* Up to two effects can overlap. Merge simultaneous impacts into one
     * short cue. The mixer can reject low-priority shots. Never queue retries. */
    if (match.hits[0] != hit0 || match.hits[1] != hit1 || match.clashes != clashes)
        (void)audio_play_effect(AUDIO_HIT);
    if (match.seconds != seconds && match.seconds >= 1u && match.seconds <= GAME_COUNTDOWN_SECONDS)
        (void)audio_play_effect(AUDIO_COUNTDOWN);

    /* Only accepted shots count. A pending press may persist across several
     * 5 ms polls or be rejected by the energy limit on the next 20 ms step. */
    if (match.accepted[0] != shot0)
        (void)audio_play_effect(AUDIO_SHOT_P1);
    if (match.accepted[1] != shot1)
        (void)audio_play_effect(AUDIO_SHOT_P2);
}

/* Only the outer loop changes presentation states. During a long frame,
 * the LCD can ask for this same foreground input and game service. */
static uint16_t lastPoll, result_since;
static bool initialized, playing, result_shown;
static bool rematch_armed, start_requested;

/**
 * @brief Initialize or poll both controllers.
 * @param[in] now Current board tick in milliseconds.
 * @return True only when both samples are valid and both sticks are calibrated.
 */
static bool read_players(uint16_t now)
{
    if (!initialized)
    {
        initialized = board_inputs_init(&sticks, &config, BOARD_FCY_HZ, now);
        return false;
    }
    if (!board_inputs_poll(&sticks, now) ||
        !joystick_get_player(&sticks, JOYSTICK_PLAYER_1, &sample[0]) ||
        !joystick_get_player(&sticks, JOYSTICK_PLAYER_2, &sample[1]) ||
        sample[0].calibrationFailed || sample[1].calibrationFailed)
    {
        initialized = false;
        return false;
    }
    return sample[0].ready && sample[1].ready;
}

/**
 * @brief Poll controls and advance an active match when the input interval expires.
 * @warning Also called during LCD transfers. Never draw or initiate another SPI transaction here.
 */
static void service_game(void)
{
    uint16_t i, now = board_millis();
    if ((uint16_t)(now - lastPoll) < BOARD_INPUT_POLL_MS)
        return;
    lastPoll = now;

    if (!read_players(now))
    {
        /* An ADC failure must not keep the previous direction active. */
        memset(input, 0, sizeof input);
        rematch_armed = false;
        start_requested = false;
    }
    else if (!playing)
    {
        start_requested = true;
    }
    else if (match.result == PLAY)
    {
        for (i = 0; i < 2; i++)
        {
            input[i].x = sample[i].moveX;
            input[i].y = sample[i].moveY;
            if (!input[i].fire)
                input[i].fire = joystick_take_fire(&sticks, i);
        }
    }
    else if (result_shown)
    {
        /* Release both buttons after the result, then press them together.
         * A press carried over from the final exchange cannot restart play. */
        if (!sample[0].fireDown && !sample[1].fireDown)
            rematch_armed = true;
        if (rematch_armed && sample[0].fireDown && sample[1].fireDown &&
            (uint16_t)(now - result_since) >= GAME_REMATCH_DELAY_MS)
            start_requested = true;
    }
    /* Keep advancing the clock and active shots during calibration. */
    if (playing && match.result == PLAY)
        advance_match(now);
}

/**
 * @brief Prepare the view and discard held restart presses before starting the clock.
 * @details Abort startup if the LCD callback reports loss of input during the redraw.
 */
static void begin_round(void)
{
    /* Clear the previous result before starting the next 30-second clock.
     * No rendering callback should turn a held restart key into a shot. */
    view_begin();
    if (!start_requested)
    {
        /* Input was lost while clearing the LCD. Recalibrate first. */
        playing = false;
        return;
    }
    start_requested = rematch_armed = result_shown = false;
    (void)joystick_reset_fire(&sticks, JOYSTICK_PLAYER_1);
    (void)joystick_reset_fire(&sticks, JOYSTICK_PLAYER_2);
    memset(input, 0, sizeof input);
    game_init(&match, board_millis());
    playing = true;
    if (sound_ready)
    {
        /* Keep both effect channels free for simultaneous opening shots. */
        audio_reset();
        audio_start_music(AUDIO_TRACK_BATTLE);
    }
}

/**
 * @brief Initialize the hardware and run the foreground loop.
 * @return The firmware runs continuously and does not normally return.
 */
int main(void)
{
    board_clock_init();
    Siqi_PinsInit();
    Siqi_SPI_Init();
    Siqi_ST7796_Init();
    Renderer_Init();

    /* Audio owns T2, T3 and OC1. A pin mapping failure leaves gameplay
     * available. The joystick ADC is initialized after digital pin setup. */
    sound_ready = board_audio_pin_init() && audio_init(BOARD_FCY_HZ);
    joystick_default_config(&config);
    lastPoll = board_millis();
    Siqi_ST7796_SetService(service_game);

    while (1)
    {
        service_game();
        if (start_requested)
            begin_round();
        if (playing && view_tick(&match, board_millis()) && !result_shown)
        {
            result_since = board_millis();
            result_shown = true;
        }
    }
}
