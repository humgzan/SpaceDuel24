/**
 * @file joystick.h
 * @brief Dual-controller calibration, axis scaling and button events. Public interface.
 * @details See the paired source for hardware behavior and timing.
 * @note AI-assisted documentation and refactoring. See docs/contributions.md.
 */
#ifndef SPACE_DUEL_24_JOYSTICK_H
#define SPACE_DUEL_24_JOYSTICK_H

#include <stdint.h>
#include <stdbool.h>

/*
 * Puzehan's joystick-module work. Generated with OpenAI Codex assistance.
 * Calibrated axis mapping and active-low button debouncing.
 */
typedef struct {
    uint16_t minimum;
    uint16_t center;
    uint16_t maximum;
} JoystickAxisCalibration;

/*
 * raw is an ADC sample in counts. Samples beyond the measured endpoints
 * are clamped. calibration contains measured minimum/center/maximum counts.
 * deadzone is the inclusive half-width around center, also in ADC counts.
 *
 * Returns -100..+100, rounded to the nearest integer percent. The entire
 * [center - deadzone, center + deadzone] interval returns zero. Each side
 * scales linearly from its dead-zone edge to its measured endpoint.
 * Negative means left/up and positive means right/down in the test program.
 * Callers multiply this percentage by their chosen maximum axis speed.
 *
 * Valid calibration requires minimum < center < maximum <= 1023 and a
 * deadzone smaller than both center-to-endpoint distances. Returns zero
 * for a null calibration pointer or an invalid calibration/deadzone.
 * This function reads no hardware and retains no state between calls.
 */
/**
 * @brief Normalize one calibrated axis.
 * @param[in] raw One 10-bit ADC reading.
 * @param[in] calibration Measured axis endpoints and center settings.
 * @param[in] deadzone Dead-zone half-width in ADC counts.
 * @return rounded movement from -100% to +100%, clamped at the endpoints. The
 *         inclusive dead zone and invalid calibration return zero.
 */
int16_t joystick_map_axis(uint16_t raw,
                          const JoystickAxisCalibration *calibration,
                          uint16_t deadzone);

// Each player's fire button needs its own state, owned by its caller.
typedef struct {
    uint16_t candidateLevel;
    uint16_t stableLevel;
    uint16_t changedAtMs;
} JoystickButtonState;

/*
 * Initialize from the current raw level (0 pressed, nonzero released) and
 * a millisecond timestamp. A button held at initialization produces its
 * first press event only after a debounced release and another press.
 * A null state pointer is ignored. Call once before button_update().
 */
/**
 * @brief Seed a button debouncer.
 * @param[out] state Caller-owned processing state.
 * @param[in] rawLevel Raw active-low button level.
 * @param[in] nowMs Wrapping 16-bit board tick in ms.
 * @details Seeds the stable and candidate levels without generating a press. Ignores null.
 */
void joystick_button_init(JoystickButtonState *state,
                          uint16_t rawLevel, uint16_t nowMs);

/*
 * Call regularly with a fresh raw level and an unsigned 16-bit millisecond
 * timestamp. The test calls once per millisecond. Timestamps may wrap at
 * 65536 ms. Calls must be less than one timestamp period apart.
 * debounceMs is 1..32767 ms. Both press and release must remain unchanged
 * for at least that interval before stableLevel changes.
 *
 * Returns 1 only when the stable level changes from released to pressed.
 * Returns 0 for all other updates, including continued holds and releases.
 * The caller consumes this event once, for example by creating one shot.
 * Null state or invalid debounceMs returns 0 without changing the state.
 * This function configures no timers or GPIO and waits for no delays.
 */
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

typedef struct {
    JoystickAxisCalibration x;
    JoystickAxisCalibration y;
    bool invertX;
    bool invertY;
} JoystickPlayerConfig;

typedef struct {
    JoystickPlayerConfig players[JOYSTICK_PLAYER_COUNT];
    uint16_t deadzone;       // Shared half-width in ADC counts.
    uint16_t debounceMs;     // 1..32767 ms.
    uint16_t centerSamples;  // 0 keeps fixed centers; otherwise 1..1024 samples.
} JoystickConfig;

typedef struct {
    uint16_t x;
    uint16_t y;
    uint16_t fireLevel;  // 0 pressed, nonzero released.
} JoystickRawInput;

typedef struct {
    uint16_t rawX;
    uint16_t rawY;
    uint16_t fireRaw;
    int16_t moveX;       // -100..+100 percent; default right is positive.
    int16_t moveY;       // -100..+100 percent; default down is positive.
    bool fireDown;      // Debounced held state.
    bool ready;         // Center calibration completed successfully.
    bool calibrationFailed;
    uint16_t pendingFire;  // Queued presses; take_fire consumes, reset_fire discards.
    uint32_t totalFirePresses;  // Diagnostic count, wraps modulo 2^32.
    bool fireOverflow;   // Sticky until init; pendingFire saturated at 65535.
} JoystickPlayerInput;

// Caller-owned storage. Use the API below to inspect/change this state.
typedef struct {
    JoystickPlayerInput input;
    JoystickButtonState button;
    uint32_t sumX;
    uint32_t sumY;
    uint16_t samples;
    bool calibrating;
    bool fireArmed;  // Internal: allow shots only after a confirmed release.
} JoystickPlayerState;

typedef struct {
    JoystickConfig config;
    JoystickPlayerState players[JOYSTICK_PLAYER_COUNT];
    uint16_t lastUpdateMs;
    bool initialized;
} JoystickState;

/* Dual-player API. All calls and event consumption run in the foreground,
 * with one owner; do not call these from ISRs. The board wrapper below the
 * joystick layer supplies ADC samples; this layer does not configure hardware.
 * Null pointers, invalid player indices or uninitialized state fail safely.
 */

// Fill defaults: deadzone 8, debounce 20 ms, 64-sample startup centering.
// P1 uses measured endpoints; P2 uses nominal 0..1023 endpoints.
// NULL is ignored. Hold both sticks centered during startup calibration.
/**
 * @brief Load controller defaults.
 * @param[out] config Configuration for both players.
 * @details Sets per-player axis limits, an 8-count dead zone, 20 ms debounce and 64 center
 *         samples. Ignores null.
 */
void joystick_default_config(JoystickConfig *config);

// Validate and copy config and initial raw samples, resetting queues/counters.
// On failure state is unchanged. Initial held buttons do not create a shot.
/**
 * @brief Initialize joystick processing.
 * @param[out] state Caller-owned processing state.
 * @param[in] config Configuration for both players.
 * @param[in] raw Two raw controller samples in index order.
 * @param[in] nowMs Wrapping 16-bit board tick in ms.
 * @return Copies valid settings and samples, clears queues and counters and suppresses held
 *         presses. A sample count of zero preserves fixed centers. Invalid input leaves state
 *         unchanged.
 */
bool joystick_init(JoystickState *state, const JoystickConfig *config,
                   const JoystickRawInput raw[JOYSTICK_PLAYER_COUNT],
                   uint16_t nowMs);

// Submit fresh samples every 1..5 ms, using a wrapping 16-bit millisecond
// timestamp. Repeated calls at the same timestamp do nothing. Calls must be
// less than 65536 ms apart. Invalid samples fail without changing state.
// Calibration averages centerSamples updates per player, outputs zero motion
// until ready, and rejects centers too near either endpoint. Presses during
// calibration are suppressed. Confirmed presses are queued independently.
/**
 * @brief Process a pair of raw samples.
 * @param[in,out] state Caller-owned processing state.
 * @param[in] raw Two raw controller samples in index order.
 * @param[in] nowMs Wrapping 16-bit board tick in ms.
 * @return Updates centering, motion and press queues. Duplicate ticks succeed without
 *         changes. Invalid samples or state return false. Check each player's ready and
 *         calibrationFailed separately.
 */
bool joystick_update(JoystickState *state,
                     const JoystickRawInput raw[JOYSTICK_PLAYER_COUNT],
                     uint16_t nowMs);

// Copy current input without consuming events. Player indices are 0/1.
// Returns false without modifying *out on error.
/**
 * @brief Read one processed player.
 * @param[in] state Caller-owned processing state.
 * @param[in] player Controller index 0 or 1.
 * @param[out] out Destination for the result.
 * @return Copies one player's snapshot without consuming presses. Leaves out unchanged on
 *         failure.
 */
bool joystick_get_player(const JoystickState *state, uint16_t player,
                         JoystickPlayerInput *out);

// Consume exactly one queued press, returning true. Returns false if empty
// or invalid. Call when the game accepts a shot; peeking never removes shots.
/**
 * @brief Consume one queued press.
 * @param[in,out] state Caller-owned processing state.
 * @param[in] player Controller index 0 or 1.
 * @return true only when it consumes one queued press.
 */
bool joystick_take_fire(JoystickState *state, uint16_t player);

// Match-boundary reset; generated with OpenAI Codex assistance.
// After a fresh sample, discard one player's queued shots without replacing
// its debounced button state with an instantaneous raw level. A held/pending
// press must complete a debounced release before a new press can fire; a key
// already confirmed released remains armed. Keeps calibration, motion, total
// count and overflow diagnostics. Does not affect the other player. Invalid state/player
// returns false without changes. The game explicitly decides when to call it.
/**
 * @brief Discard fire events at a match boundary.
 * @param[in,out] state Caller-owned processing state.
 * @param[in] player Controller index 0 or 1.
 * @return Clears that player's queue. A held or pending press requires a debounced release
 *         before rearming. Invalid state or player returns false.
 */
bool joystick_reset_fire(JoystickState *state, uint16_t player);

// Apply measured axis endpoints/centers and optional direction reversal to
// one player. Completes/cancels centering and preserves queued fire events.
// Returns false without changing state for invalid calibration/player.
/**
 * @brief Apply measured axis calibration.
 * @param[in,out] state Caller-owned processing state.
 * @param[in] player Controller index 0 or 1.
 * @param[in] calibration Measured axis endpoints and center settings.
 * @return Applies the new axes, ends centering and recomputes motion. Preserves queued
 *         presses. Rejects invalid input without changes.
 */
bool joystick_set_calibration(JoystickState *state, uint16_t player,
                              const JoystickPlayerConfig *calibration);

// Restart center averaging for one released, centered joystick. Keeps queued
// shots; motion is zero until ready. False if centerSamples is 0 or invalid.
/**
 * @brief Restart center calibration.
 * @param[in,out] state Caller-owned processing state.
 * @param[in] player Controller index 0 or 1.
 * @return Restarts center averaging with zero motion and preserves queued presses. Returns
 *         false for fixed centers or invalid input.
 */
bool joystick_recalibrate(JoystickState *state, uint16_t player);

#endif
