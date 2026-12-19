/**
 * @file board.h
 * @brief Shared clock, input adapter and peripheral pin routing. Public interface.
 * @details See the paired source for hardware behavior and timing.
 * @note AI-assisted documentation and refactoring. See docs/contributions.md.
 */
#ifndef SPACE_DUEL_24_BOARD_H
#define SPACE_DUEL_24_BOARD_H

#include "../joystick/joystick.h"

// Shared-time polling target agreed with resources.md; not a timer allocation.
#define BOARD_INPUT_POLL_MS 5u /**< Target controller service interval in ms. */

/* Puzehan's board input adapter. Generated with OpenAI Codex assistance.
 * These calls own the six input pins and ADC1. Clock selection, PPS, screen,
 * audio and the shared millisecond timer belong to the team board startup.
 * Run all input calls in foreground; keep Timer1 ISR limited to its tick.
 */

// Initialize both sets of pins and ADC1 for the actual FCY (1..16 MHz).
// The first poll timestamp is based on nowMs. Returns false on invalid config
// or ADC failure. Software state is unchanged on failure; ADC/pin setup may
// already have happened, so retry initialization before polling.
/**
 * @brief Initialize both controllers and ADC1.
 * @param[out] state Caller-owned processing state.
 * @param[in] config Configuration for both players.
 * @param[in] instructionHz Instruction frequency in Hz, 1 to 16 MHz.
 * @param[in] nowMs Wrapping 16-bit board tick in ms.
 * @return Configures ADC1 and six input pins, samples both players and initializes their
 *         state. On failure the state is unchanged, but hardware may already be configured.
 */
bool board_inputs_init(JoystickState *state, const JoystickConfig *config,
                       uint32_t instructionHz, uint16_t nowMs);

// Poll both axes and fire keys, then update processing. The team normally
// calls this every BOARD_INPUT_POLL_MS using its shared millisecond clock.
// This function creates no timer/ISR and does not impose a scheduling delay.
// Identical timestamps skip duplicate conversions after checking pin modes.
// Returns false for invalid GPIO/analog modes, SOSC ownership or ADC failure;
// software state is unchanged. Restore shared board settings before retrying.
/**
 * @brief Sample and process both controllers.
 * @param[in,out] state Caller-owned processing state.
 * @param[in] nowMs Wrapping 16-bit board tick in ms.
 * @return Checks pin modes, then samples both players. A repeated timestamp skips conversion.
 *         Invalid state, pin conflicts or a read failure return false.
 */
bool board_inputs_poll(JoystickState *state, uint16_t nowMs);

/* Start Timer1 at 1 ms with FRCPLL selected by configuration bits.
 * Read the wrapping 16-bit timestamp with unsigned subtraction. */
#define BOARD_FCY_HZ 16000000UL /**< Nominal instruction frequency in Hz with FRCPLL. */
/**
 * @brief Start the shared Timer1 clock.
 * @details Waits for PLL lock, clears the tick counter and starts Timer1 at 1 ms per tick.
 */
void board_clock_init(void);

/**
 * @brief Read the shared tick.
 * @return milliseconds since clock initialization, wrapping every 65,536 ms.
 */
uint16_t board_millis(void);

/**
 * @brief Route audio PWM to RP7.
 * @return Sets RB7 as an output and maps OC1 to RP7. Returns true if the mapping reads back
 *         correctly.
 */
bool board_audio_pin_init(void);

/**
 * @brief Set TFT control pins and map SPI1 outputs.
 * @details Maps SCK1 to RP8 and SDO1 to RP9. Sets RB10-RB12 for chip select, data/command and
 *         reset. Preserves RP7 and the joystick analog channels.
 */
void Siqi_PinsInit(void);

#endif
