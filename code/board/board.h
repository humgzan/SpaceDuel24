#ifndef SPACE_DUEL_24_BOARD_H
#define SPACE_DUEL_24_BOARD_H

#include "../joystick/joystick.h"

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

// Poll both axes and fire keys, then update input processing, normally once
// per ms. Calls at the same timestamp skip duplicate conversions. Returns
// false if sampling fails; no partial player samples are submitted.
bool board_inputs_poll(JoystickState *state, uint16_t nowMs);

#endif
