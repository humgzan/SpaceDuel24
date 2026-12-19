/**
 * @file board.h
 * @brief Declare the shared clock, controller and pin setup functions.
 *
 * @author Puze Han (inputs), Siqi Chen (display)
 * @author Justin Xu (audio), Jason Zhang (board integration)
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * OpenAI Codex assisted with integration, formatting and comments.
 * Reference: Microchip PIC24FJ64GA002 data sheet, DS39881E.
 */

#ifndef SPACE_DUEL_24_BOARD_H
#define SPACE_DUEL_24_BOARD_H

#include "../joystick/joystick.h"

/* Poll in the foreground using the shared millisecond tick. */
#define BOARD_INPUT_POLL_MS 5u /**< Target controller service interval in ms. */

/* The input adapter uses ADC1 and six pins. OpenAI Codex assisted with the
 * adapter. */

/**
 * @brief Initialize both controllers and ADC1.
 * @param[out] state Caller-owned processing state.
 * @param[in] config Configuration for both players.
 * @param[in] instructionHz Instruction frequency in Hz, 1 to 16 MHz.
 * @param[in] nowMs Wrapping 16-bit board tick in ms.
 * @return True on success. Failure preserves state but may change pin modes.
 */
bool board_inputs_init(JoystickState *state, const JoystickConfig *config,
                       uint32_t instructionHz, uint16_t nowMs);

/**
 * @brief Sample and process both controllers.
 * @param[in,out] state Caller-owned processing state.
 * @param[in] nowMs Wrapping 16-bit board tick in ms.
 * @return True on a fresh sample or duplicate tick. False on input errors.
 * @note Call from the foreground. Keep Timer1 free of ADC work.
 */
bool board_inputs_poll(JoystickState *state, uint16_t nowMs);

#define BOARD_FCY_HZ 16000000UL /**< FRCPLL instruction clock in Hz. */

/**
 * @brief Start the shared Timer1 clock.
 * @details Wait for PLL lock, reset the count and tick every millisecond.
 */
void board_clock_init(void);

/**
 * @brief Read the tick. Use unsigned subtraction across wraparound.
 * @return Milliseconds since clock initialization, modulo 65536.
 */
uint16_t board_millis(void);

/**
 * @brief Route audio PWM to RP7.
 * @return True if OC1 reads back on RP7 after RB7 becomes an output.
 */
bool board_audio_pin_init(void);

/**
 * @brief Set TFT control pins and map SPI1 outputs.
 * @details Maps SCK1 to RP8 and SDO1 to RP9. Sets RB10-RB12 for chip select,
 *     data/command and reset. Preserves RP7 and the joystick analog channels.
 */
void Siqi_PinsInit(void);

#endif
