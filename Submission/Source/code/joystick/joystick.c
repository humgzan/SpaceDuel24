/**
 * @file joystick.c
 * @brief Map dual joystick inputs and queue debounced fire events.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Controller input: Puze Han.
 * OpenAI Codex assisted with implementation and documentation.
 * Reference: Microchip PIC24FJ64GA002 data sheet, DS39881E.
 */

/* The caller supplies samples and a wrapping millisecond clock. Each player
 * has independent calibration and button state. */
#include "joystick.h"
#include <stddef.h>
#include <string.h>

/* Return true if both sides of the dead zone leave a usable ADC span. */
static bool axis_valid(const JoystickAxisCalibration *axis, uint16_t deadzone)
{
    return axis != NULL && axis->maximum <= 1023u &&
           axis->minimum < axis->center && axis->center < axis->maximum &&
           deadzone < axis->center - axis->minimum &&
           deadzone < axis->maximum - axis->center;
}

/* Map one ADC count to a signed percentage. Invalid calibration yields zero. */
int16_t joystick_map_axis(uint16_t raw,
                          const JoystickAxisCalibration *calibration,
                          uint16_t deadzone)
{
    uint16_t lower;  /* Lower edge of the dead zone in counts. */
    uint16_t upper;  /* Upper edge of the dead zone in counts. */
    uint16_t span;  /* Usable counts on the selected side. */
    uint32_t distance;  /* Distance past the dead zone in counts. */

    if (!axis_valid(calibration, deadzone)) {
        return 0;
    }

    if (raw <= calibration->minimum) {
        return -100;
    }
    if (raw >= calibration->maximum) {
        return 100;
    }

    lower = calibration->center - deadzone;
    upper = calibration->center + deadzone;

    // Use 32-bit products: a PIC24's 16-bit int cannot hold 515 * 100.
    if (raw < lower) {
        span = lower - calibration->minimum;
        distance = (uint32_t)(lower - raw);
        return -(int16_t)((distance * 100u + span / 2u) / span);
    }
    if (raw > upper) {
        span = calibration->maximum - upper;
        distance = (uint32_t)(raw - upper);
        return (int16_t)((distance * 100u + span / 2u) / span);
    }

    return 0;
}

/* Seed both levels at nowMs so a held switch cannot fire on startup. */
void joystick_button_init(JoystickButtonState *state,
                          uint16_t rawLevel, uint16_t nowMs)
{
    if (state == NULL) {
        return;
    }

    state->candidateLevel = (rawLevel != 0u);
    state->stableLevel = state->candidateLevel;
    state->changedAtMs = nowMs;
}

/* Return one only after a new low level survives the debounce interval. */
uint16_t joystick_button_update(JoystickButtonState *state,
                                uint16_t rawLevel, uint16_t nowMs,
                                uint16_t debounceMs)
{
    uint16_t level = (rawLevel != 0u);  /* Zero means pressed. */

    if (state == NULL || debounceMs == 0u || debounceMs > 32767u) {
        return 0;
    }

    /* Restart the stability interval on every transition, including bounce. */
    if (level != state->candidateLevel) {
        state->candidateLevel = level;
        state->changedAtMs = nowMs;
    }

    if (state->candidateLevel == state->stableLevel ||
        (uint16_t)(nowMs - state->changedAtMs) < debounceMs) {
        return 0;
    }

    state->stableLevel = state->candidateLevel;
    return (state->stableLevel == 0u);
}

/* Return true only when both axes accept the configured dead zone. */
static bool player_config_valid(const JoystickPlayerConfig *player,
                                uint16_t deadzone)
{
    return player != NULL && axis_valid(&player->x, deadzone) &&
           axis_valid(&player->y, deadzone);
}

/* Check all four readings before allowing either player to advance. */
static bool raw_valid(const JoystickRawInput raw[JOYSTICK_PLAYER_COUNT])
{
    uint16_t player;  /* Index of the controller being checked. */
    if (raw == NULL) {
        return false;
    }
    for (player = 0; player < JOYSTICK_PLAYER_COUNT; ++player) {
        if (raw[player].x > 1023u || raw[player].y > 1023u) {
            return false;
        }
    }
    return true;
}

/* A release needs a stable high level for the entire debounce interval. */
static bool button_released(const JoystickButtonState *button,
                             uint16_t nowMs, uint16_t debounceMs)
{
    return button->stableLevel != 0u && button->candidateLevel != 0u &&
           (uint16_t)(nowMs - button->changedAtMs) >= debounceMs;
}

/* Apply calibration and axis inversion. Suppress movement until ready. */
static void update_motion(JoystickState *state, uint16_t player)
{
    /* Current player snapshot. */
    JoystickPlayerInput *input = &state->players[player].input;
    /* Per-axis settings. */
    const JoystickPlayerConfig *config = &state->config.players[player];
    input->moveX = 0;
    input->moveY = 0;
    if (input->ready) {
        input->moveX = joystick_map_axis(input->rawX, &config->x,
                                        state->config.deadzone);
        input->moveY = joystick_map_axis(input->rawY, &config->y,
                                        state->config.deadzone);
        if (config->invertX) {
            input->moveX = -input->moveX;
        }
        if (config->invertY) {
            input->moveY = -input->moveY;
        }
    }
}

/* Load measured P1 endpoints and nominal P2 limits. Ignore a null output. */
void joystick_default_config(JoystickConfig *config)
{
    if (config == NULL) {
        return;
    }
    memset(config, 0, sizeof *config);
    config->players[0].x = (JoystickAxisCalibration){0u, 507u, 1022u};
    config->players[0].y = (JoystickAxisCalibration){0u, 504u, 1018u};
    config->players[1].x = (JoystickAxisCalibration){0u, 512u, 1023u};
    config->players[1].y = (JoystickAxisCalibration){0u, 512u, 1023u};
    config->deadzone = 8u;
    config->debounceMs = 20u;
    config->centerSamples = 64u;
}

/* Initialize both controllers at nowMs. Reject invalid settings or samples
 * before writing to state. */
bool joystick_init(JoystickState *state, const JoystickConfig *config,
                   const JoystickRawInput raw[JOYSTICK_PLAYER_COUNT],
                   uint16_t nowMs)
{
    uint16_t player;  /* Controller index. */
    JoystickConfig savedConfig;  /* Preserved across a state reset. */
    /* Initial readings copied before clearing caller storage. */
    JoystickRawInput savedRaw[JOYSTICK_PLAYER_COUNT];
    if (state == NULL || config == NULL || !raw_valid(raw) ||
        config->debounceMs == 0u || config->debounceMs > 32767u ||
        config->centerSamples > 1024u) {
        return false;
    }
    for (player = 0; player < JOYSTICK_PLAYER_COUNT; ++player) {
        if (!player_config_valid(&config->players[player], config->deadzone)) {
            return false;
        }
    }
    // Permit reinitialization using the state's own config.
    savedConfig = *config;
    memcpy(savedRaw, raw, sizeof savedRaw);
    memset(state, 0, sizeof *state);
    state->config = savedConfig;
    state->lastUpdateMs = nowMs;
    state->initialized = true;
    for (player = 0; player < JOYSTICK_PLAYER_COUNT; ++player) {
        /* State of this player. */
        JoystickPlayerState *p = &state->players[player];
        joystick_button_init(&p->button, savedRaw[player].fireLevel, nowMs);
        p->input.rawX = savedRaw[player].x;
        p->input.rawY = savedRaw[player].y;
        p->input.fireRaw = (savedRaw[player].fireLevel != 0u);
        p->input.fireDown = (p->button.stableLevel == 0u);
        p->fireArmed = !p->input.fireDown;
        p->calibrating = (state->config.centerSamples != 0u);
        p->input.ready = !p->calibrating;
        update_motion(state, player);
    }
    return true;
}

/* Process one pair of samples per tick. Return false on invalid input. A
 * valid update can still report a calibration failure for one player. */
bool joystick_update(JoystickState *state,
                     const JoystickRawInput raw[JOYSTICK_PLAYER_COUNT],
                     uint16_t nowMs)
{
    uint16_t player;  /* Controller index. */
    if (state == NULL || !state->initialized || !raw_valid(raw)) {
        return false;
    }
    if (nowMs == state->lastUpdateMs) {
        return true;
    }
    state->lastUpdateMs = nowMs;
    for (player = 0; player < JOYSTICK_PLAYER_COUNT; ++player) {
        /* Independent filter state. */
        JoystickPlayerState *p = &state->players[player];
        /* Active axis settings. */
        JoystickPlayerConfig *config = &state->config.players[player];
        /* Record a new press only after the switch settles. */
        bool pressed = joystick_button_update(&p->button, raw[player].fireLevel,
                                              nowMs, state->config.debounceMs);
        p->input.rawX = raw[player].x;
        p->input.rawY = raw[player].y;
        p->input.fireRaw = (raw[player].fireLevel != 0u);
        p->input.fireDown = (p->button.stableLevel == 0u);
        /* Suppress held inputs across round boundaries until a stable
         * release. */
        if (!p->fireArmed && button_released(&p->button, nowMs,
                                             state->config.debounceMs)) {
            p->fireArmed = true;
        }
        if (p->calibrating) {
            /* Candidate centers must leave room for the dead zone on both
             * sides. */
            JoystickPlayerConfig measured = *config;
            pressed = false;
            p->sumX += raw[player].x;
            p->sumY += raw[player].y;
            ++p->samples;
            /* Commit both averages together once the sample window is full. */
            if (p->samples == state->config.centerSamples) {
                measured.x.center = (uint16_t)(p->sumX / p->samples);
                measured.y.center = (uint16_t)(p->sumY / p->samples);
                p->calibrating = false;
                if (player_config_valid(&measured, state->config.deadzone)) {
                    *config = measured;
                    p->input.ready = true;
                } else {
                    p->input.calibrationFailed = true;
                }
            }
        }
        update_motion(state, player);
        /* Count each accepted edge once. Saturate the queue instead of
         * wrapping. */
        if (pressed && p->input.ready && p->fireArmed) {
            ++p->input.totalFirePresses;
            if (p->input.pendingFire == 65535u) {
                p->input.fireOverflow = true;
            } else {
                ++p->input.pendingFire;
            }
        }
    }
    return true;
}

/* Copy one snapshot without consuming events. Leave out unchanged on
 * failure. */
bool joystick_get_player(const JoystickState *state, uint16_t player,
                         JoystickPlayerInput *out)
{
    if (state == NULL || !state->initialized || out == NULL ||
        player >= JOYSTICK_PLAYER_COUNT) {
        return false;
    }
    *out = state->players[player].input;
    return true;
}

/* Return true only if a queued press was removed for this player. */
bool joystick_take_fire(JoystickState *state, uint16_t player)
{
    if (state == NULL || !state->initialized || player >= JOYSTICK_PLAYER_COUNT ||
        state->players[player].input.pendingFire == 0u) {
        return false;
    }
    --state->players[player].input.pendingFire;
    return true;
}

/* Discard queued shots for one player while preserving calibration and
 * totals. */
bool joystick_reset_fire(JoystickState *state, uint16_t player)
{
    JoystickPlayerState *p;  /* Controller whose fire queue will be cleared. */
    if (state == NULL || !state->initialized || player >= JOYSTICK_PLAYER_COUNT) {
        return false;
    }
    p = &state->players[player];
    p->input.pendingFire = 0u;
    // A previously confirmed release remains valid; a held or pending low
    // edge must qualify a release in joystick_update() before rearming.
    p->fireArmed = p->fireArmed && p->button.stableLevel != 0u &&
                   p->button.candidateLevel != 0u;
    return true;
}

/* Apply both axes together. Invalid settings leave the player unchanged. */
bool joystick_set_calibration(JoystickState *state, uint16_t player,
                              const JoystickPlayerConfig *calibration)
{
    JoystickPlayerState *p;  /* Target for the new calibration. */
    if (state == NULL || !state->initialized || player >= JOYSTICK_PLAYER_COUNT ||
        !player_config_valid(calibration, state->config.deadzone)) {
        return false;
    }
    p = &state->players[player];
    state->config.players[player] = *calibration;
    p->calibrating = false;
    p->input.ready = true;
    p->input.calibrationFailed = false;
    update_motion(state, player);
    return true;
}

/* Begin a new center average. Return false when fixed centers are in use. */
bool joystick_recalibrate(JoystickState *state, uint16_t player)
{
    JoystickPlayerState *p;  /* Player whose center sums will restart. */
    if (state == NULL || !state->initialized || player >= JOYSTICK_PLAYER_COUNT ||
        state->config.centerSamples == 0u) {
        return false;
    }
    p = &state->players[player];
    p->sumX = 0;
    p->sumY = 0;
    p->samples = 0;
    p->calibrating = true;
    p->input.ready = false;
    p->input.calibrationFailed = false;
    update_motion(state, player);
    return true;
}
