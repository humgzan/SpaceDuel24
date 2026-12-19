/**
 * @file joystick.h
 * @brief Define the two-player input API and its caller-owned state.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Controller input: Puze Han.
 * OpenAI Codex assisted with implementation and documentation.
 * Reference: Microchip PIC24FJ64GA002 data sheet, DS39881E.
 */

#ifndef SPACE_DUEL_24_JOYSTICK_H
#define SPACE_DUEL_24_JOYSTICK_H

#include <stdint.h>
#include <stdbool.h>

/* Endpoints and center are 10-bit ADC counts. The center must leave more
 * than one dead-zone half-width on each side. */
typedef struct {
    uint16_t minimum;
    uint16_t center;
    uint16_t maximum;
} JoystickAxisCalibration;

/* Scale each side of the dead zone separately so unequal travel still gives
 * full movement in both directions. */

/**
 * @brief Normalize one calibrated axis.
 * @param[in] raw One 10-bit ADC reading.
 * @param[in] calibration Measured axis endpoints and center settings.
 * @param[in] deadzone Dead-zone half-width in ADC counts.
 * @return Rounded movement from -100% to +100%, clamped at the endpoints. The
 *         inclusive dead zone and invalid calibration return zero.
 */
int16_t joystick_map_axis(uint16_t raw,
                          const JoystickAxisCalibration *calibration,
                          uint16_t deadzone);

// Each player's fire button needs its own state, owned by its caller.
typedef struct {
    uint16_t candidateLevel;  /**< Most recent raw switch level. */
    uint16_t stableLevel;     /**< Last level to pass debounce. */
    uint16_t changedAtMs;     /**< Tick of the last raw change, in ms. */
} JoystickButtonState;

/**
 * @brief Seed a button debouncer.
 * @param[out] state Caller-owned processing state.
 * @param[in] rawLevel Raw active-low button level.
 * @param[in] nowMs Wrapping 16-bit board tick in ms.
 * @details Seeds the stable and candidate levels without generating a press.
 *     Ignores null.
 * @note A button held at startup must be released before the first press event.
 */
void joystick_button_init(JoystickButtonState *state,
                          uint16_t rawLevel, uint16_t nowMs);

/* Sample more often than the 16-bit tick wraps. Both edges must remain
 * stable for the debounce interval. */

/**
 * @brief Detect one debounced press.
 * @param[in,out] state Caller-owned processing state.
 * @param[in] rawLevel Raw active-low button level.
 * @param[in] nowMs Wrapping 16-bit board tick in ms.
 * @param[in] debounceMs Stable interval in ms, 1 to 32767.
 * @return 1 once on a debounced press and 0 for release, hold or invalid input.
 */
uint16_t joystick_button_update(JoystickButtonState *state,
                                uint16_t rawLevel, uint16_t nowMs,
                                uint16_t debounceMs);

#define JOYSTICK_PLAYER_COUNT 2u /**< Independent player states. */
#define JOYSTICK_PLAYER_1 0u /**< Bottom controller index. */
#define JOYSTICK_PLAYER_2 1u /**< Top controller index. */

/* Calibrate each axis separately. Inversion reverses the final percentage. */
typedef struct {
    JoystickAxisCalibration x;
    JoystickAxisCalibration y;
    bool invertX;
    bool invertY;
} JoystickPlayerConfig;

/* Timing and dead-zone settings apply to both players. */
typedef struct {
    JoystickPlayerConfig players[JOYSTICK_PLAYER_COUNT];
    uint16_t deadzone;       // Shared half-width in ADC counts.
    uint16_t debounceMs;     // 1..32767 ms.
    uint16_t centerSamples;  // 0 for fixed centers, else 1 to 1024.
} JoystickConfig;

/* One hardware sample contains two ADC counts and the raw switch level. */
typedef struct {
    uint16_t x;
    uint16_t y;
    uint16_t fireLevel;  // 0 pressed, nonzero released.
} JoystickRawInput;

/* The latest input includes both raw readings and normalized motion. */
typedef struct {
    uint16_t rawX;
    uint16_t rawY;
    uint16_t fireRaw;
    int16_t moveX;       // -100..+100 percent; default right is positive.
    int16_t moveY;       // -100..+100 percent; default down is positive.
    bool fireDown;      // Debounced held state.
    bool ready;         // Center calibration completed successfully.
    bool calibrationFailed;  /* The measured center failed validation. */
    uint16_t pendingFire;  // Presses waiting for the game.
    uint32_t totalFirePresses;  // Diagnostic count, wraps modulo 2^32.
    bool fireOverflow;   // Sticky until init; pendingFire saturated at 65535.
} JoystickPlayerInput;

// Caller-owned storage. Use the API below to inspect/change this state.
typedef struct {
    JoystickPlayerInput input;
    JoystickButtonState button;
    /* Center sums use 32 bits for up to 1024 samples per axis. */
    uint32_t sumX;
    uint32_t sumY;
    uint16_t samples;
    bool calibrating;
    bool fireArmed;  // Internal: allow shots only after a confirmed release.
} JoystickPlayerState;

/* Shared clock and settings with independent player queues. */
typedef struct {
    JoystickConfig config;
    JoystickPlayerState players[JOYSTICK_PLAYER_COUNT];
    uint16_t lastUpdateMs;  /**< Tick of the last accepted pair, in ms. */
    bool initialized;
} JoystickState;

/* Dual-player API. All calls and event consumption run in the foreground,
 * with one owner; do not call these from ISRs. The board wrapper below the
 * joystick layer supplies ADC samples; this layer does not configure hardware.
 * Null pointers, invalid player indices or uninitialized state fail safely.
 */

/**
 * @brief Load controller defaults.
 * @param[out] config Configuration for both players.
 * @details Sets per-player axis limits, an 8-count dead zone, 20 ms debounce
 *     and 64 center samples. Ignores null.
 * @note P1 uses measured endpoints. P2 starts with nominal 0 to 1023 limits.
 */
void joystick_default_config(JoystickConfig *config);

/**
 * @brief Initialize joystick processing.
 * @param[out] state Caller-owned processing state.
 * @param[in] config Configuration for both players.
 * @param[in] raw Two raw controller samples in index order.
 * @param[in] nowMs Wrapping 16-bit board tick in ms.
 * @return True on success. Invalid settings or samples leave state unchanged.
 */
bool joystick_init(JoystickState *state, const JoystickConfig *config,
                   const JoystickRawInput raw[JOYSTICK_PLAYER_COUNT],
                   uint16_t nowMs);

/* Submit samples every 1 to 5 ms. Keep both sticks centered during startup.
 * Motion and new presses are suppressed until calibration finishes. */

/**
 * @brief Process a pair of raw samples.
 * @param[in,out] state Caller-owned processing state.
 * @param[in] raw Two raw controller samples in index order.
 * @param[in] nowMs Wrapping 16-bit board tick in ms.
 * @return False for invalid input. A duplicate tick succeeds without changes.
 */
bool joystick_update(JoystickState *state,
                     const JoystickRawInput raw[JOYSTICK_PLAYER_COUNT],
                     uint16_t nowMs);

/**
 * @brief Read one processed player.
 * @param[in] state Caller-owned processing state.
 * @param[in] player Controller index 0 or 1.
 * @param[out] out Destination for the result.
 * @return True on success. Failure leaves out unchanged.
 */
bool joystick_get_player(const JoystickState *state, uint16_t player,
                         JoystickPlayerInput *out);

/**
 * @brief Consume one queued press.
 * @param[in,out] state Caller-owned processing state.
 * @param[in] player Controller index 0 or 1.
 * @return True only when it consumes one queued press.
 */
bool joystick_take_fire(JoystickState *state, uint16_t player);

/* Call after a fresh sample. The other player's queue and both totals
 * survive. */

/**
 * @brief Discard fire events at a match boundary.
 * @param[in,out] state Caller-owned processing state.
 * @param[in] player Controller index 0 or 1.
 * @return False on invalid input. A held switch must be released to rearm.
 */
bool joystick_reset_fire(JoystickState *state, uint16_t player);

/**
 * @brief Apply measured axis calibration.
 * @param[in,out] state Caller-owned processing state.
 * @param[in] player Controller index 0 or 1.
 * @param[in] calibration Measured axis endpoints and center settings.
 * @return True if both axes were applied. Queued presses are preserved.
 */
bool joystick_set_calibration(JoystickState *state, uint16_t player,
                              const JoystickPlayerConfig *calibration);

/**
 * @brief Restart center calibration.
 * @param[in,out] state Caller-owned processing state.
 * @param[in] player Controller index 0 or 1.
 * @return False for fixed centers or invalid input. Queued presses survive.
 */
bool joystick_recalibrate(JoystickState *state, uint16_t player);

#endif
