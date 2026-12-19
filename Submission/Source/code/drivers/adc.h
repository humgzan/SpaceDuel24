/**
 * @file adc.h
 * @brief Declare the foreground ADC1 interface for the joystick axes.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Controller input: Puze Han.
 * OpenAI Codex assisted with implementation and documentation.
 * Reference: Microchip PIC24FJ64GA002 data sheet, DS39881E.
 */

#ifndef SPACE_DUEL_24_ADC_H
#define SPACE_DUEL_24_ADC_H

#include <stdbool.h>
#include <stdint.h>

/* The board sets analog pin modes. Only one foreground caller may own ADC1. */
/**
 * @brief Configure ADC1.
 * @param[in] instructionHz Instruction frequency in Hz, 1 to 16 MHz.
 * @return True on success. A clock outside 1 to 16 MHz leaves ADC1 unchanged.
 */
bool adc_init(uint32_t instructionHz);

/**
 * @brief Sample one analog channel.
 * @param[in] channel Physical ADC channel 0 to 5 or 9 to 12.
 * @param[out] out Destination for the result.
 * @return True for a 10-bit result. On failure, out is unchanged.
 */
bool adc_read(uint16_t channel, uint16_t *out);

#endif
