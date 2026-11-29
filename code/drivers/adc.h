#ifndef SPACE_DUEL_24_ADC_H
#define SPACE_DUEL_24_ADC_H

#include <stdbool.h>
#include <stdint.h>

/* Generated with OpenAI Codex assistance for Puzehan's input module.
 * ADC1 is owned by this driver. Call from foreground only, with no other
 * ADC1 user running concurrently. GPIO/analog pin modes are set by board.c.
 */

// Initialize at the actual instruction frequency, 1..16 MHz inclusive.
// Returns false for unsupported frequencies before changing registers.
bool adc_init(uint32_t instructionHz);

// Sample a physical ADC channel (0..5 or 9..12). Return 0..1023 through out.
// Returns false for invalid arguments, ADC off, or bounded conversion timeout.
// On failure *out is unchanged. Polling is limited to one ADC conversion.
bool adc_read(uint16_t channel, uint16_t *out);

#endif
