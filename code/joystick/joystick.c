/**
 * @file joystick.c
 * @brief Dual-controller calibration, axis scaling and button events. Implementation.
 * @details See docs/architecture.md and docs/resources.md for integration boundaries.
 * @note AI-assisted documentation and refactoring. See docs/contributions.md.
 */
/*
 * Puzehan's joystick-module work. Generated with OpenAI Codex assistance.
 * Implements the calibrated mapping and button debounce API in joystick.h.
 * Hardware sampling and chip configuration are supplied by the caller.
 */
#include "joystick.h"
#include <stddef.h>
#include <string.h>

static bool axis_valid(const JoystickAxisCalibration *axis, uint16_t deadzone)
{
    return axis != NULL && axis->maximum <= 1023u &&
           axis->minimum < axis->center && axis->center < axis->maximum &&
           deadzone < axis->center - axis->minimum &&
           deadzone < axis->maximum - axis->center;
}

int16_t joystick_map_axis(uint16_t raw,
                          const JoystickAxisCalibration *calibration,
                          uint16_t deadzone)
{
    uint16_t lower;
    uint16_t upper;
    uint16_t span;
    uint32_t distance;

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

uint16_t joystick_button_update(JoystickButtonState *state,
                                uint16_t rawLevel, uint16_t nowMs,
                                uint16_t debounceMs)
{
    uint16_t level = (rawLevel != 0u);

    if (state == NULL || debounceMs == 0u || debounceMs > 32767u) {
        return 0;
    }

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

static bool player_config_valid(const JoystickPlayerConfig *player,
                                uint16_t deadzone)
{
    return player != NULL && axis_valid(&player->x, deadzone) &&
           axis_valid(&player->y, deadzone);
}

static bool raw_valid(const JoystickRawInput raw[JOYSTICK_PLAYER_COUNT])
{
    uint16_t player;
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

// A raw high alone is not a release. This also rejects a pending low edge
// while stableLevel is still high. Generated with OpenAI Codex assistance.
static bool button_released(const JoystickButtonState *button,
                             uint16_t nowMs, uint16_t debounceMs)
{
    return button->stableLevel != 0u && button->candidateLevel != 0u &&
           (uint16_t)(nowMs - button->changedAtMs) >= debounceMs;
}

static void update_motion(JoystickState *state, uint16_t player)
{
    JoystickPlayerInput *input = &state->players[player].input;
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

bool joystick_init(JoystickState *state, const JoystickConfig *config,
                   const JoystickRawInput raw[JOYSTICK_PLAYER_COUNT],
                   uint16_t nowMs)
{
    uint16_t player;
    JoystickConfig savedConfig;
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

bool joystick_update(JoystickState *state,
                     const JoystickRawInput raw[JOYSTICK_PLAYER_COUNT],
                     uint16_t nowMs)
{
    uint16_t player;
    if (state == NULL || !state->initialized || !raw_valid(raw)) {
        return false;
    }
    if (nowMs == state->lastUpdateMs) {
        return true;
    }
    state->lastUpdateMs = nowMs;
    for (player = 0; player < JOYSTICK_PLAYER_COUNT; ++player) {
        JoystickPlayerState *p = &state->players[player];
        JoystickPlayerConfig *config = &state->config.players[player];
        bool pressed = joystick_button_update(&p->button, raw[player].fireLevel,
                                              nowMs, state->config.debounceMs);
        p->input.rawX = raw[player].x;
        p->input.rawY = raw[player].y;
        p->input.fireRaw = (raw[player].fireLevel != 0u);
        p->input.fireDown = (p->button.stableLevel == 0u);
        if (!p->fireArmed && button_released(&p->button, nowMs,
                                             state->config.debounceMs)) {
            p->fireArmed = true;
        }
        if (p->calibrating) {
            JoystickPlayerConfig measured = *config;
            pressed = false;
            p->sumX += raw[player].x;
            p->sumY += raw[player].y;
            ++p->samples;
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

bool joystick_take_fire(JoystickState *state, uint16_t player)
{
    if (state == NULL || !state->initialized || player >= JOYSTICK_PLAYER_COUNT ||
        state->players[player].input.pendingFire == 0u) {
        return false;
    }
    --state->players[player].input.pendingFire;
    return true;
}

bool joystick_reset_fire(JoystickState *state, uint16_t player)
{
    JoystickPlayerState *p;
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

bool joystick_set_calibration(JoystickState *state, uint16_t player,
                              const JoystickPlayerConfig *calibration)
{
    JoystickPlayerState *p;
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

bool joystick_recalibrate(JoystickState *state, uint16_t player)
{
    JoystickPlayerState *p;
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
