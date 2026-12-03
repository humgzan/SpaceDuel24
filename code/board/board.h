#ifndef SPACE_DUEL_24_BOARD_H
#define SPACE_DUEL_24_BOARD_H

#include "../joystick/joystick.h"

// Shared-time polling target agreed with resources.md; not a timer allocation.
#define BOARD_INPUT_POLL_MS 5u

/* Puzehan's board input adapter. Generated with OpenAI Codex assistance.
 * These calls own the six input pins and ADC1. Clock selection, PPS, screen,
 * audio and the shared millisecond timer belong to the team board startup.
 * Run all input calls in foreground; keep Timer1 ISR limited to its tick.
 */

// Initialize both sets of pins and ADC1 for the actual FCY (1..16 MHz).
// The first poll timestamp is based on nowMs. Returns false on invalid config
// or ADC failure. Software state is unchanged on failure; ADC/pin setup may
// already have happened, so retry initialization before polling.
bool board_inputs_init(JoystickState *state, const JoystickConfig *config,
                       uint32_t instructionHz, uint16_t nowMs);

// Poll both axes and fire keys, then update processing. The team normally
// calls this every BOARD_INPUT_POLL_MS using its shared millisecond clock.
// This function creates no timer/ISR and does not impose a scheduling delay.
// Identical timestamps skip duplicate conversions after checking pin modes.
// Returns false for invalid GPIO/analog modes, SOSC ownership or ADC failure;
// software state is unchanged. Restore shared board settings before retrying.
bool board_inputs_poll(JoystickState *state, uint16_t nowMs);

#endif
