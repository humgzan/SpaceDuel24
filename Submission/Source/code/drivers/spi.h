/**
 * @file spi.h
 * @brief Declare synchronous SPI1 transfers and error reporting.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Display: Siqi Chen.
 * OpenAI Codex assisted with integration, formatting and comments.
 * Reference: Microchip PIC24FJ64GA002 data sheet, DS39881E.
 */

#ifndef SIQI_SPI_H
#define SIQI_SPI_H
#include <stdint.h>

/**
 * @brief Start SPI1 as an 8-bit master and clear the fault latch.
 * @details Use CKP = 0 and CKE = 1 for the TFT.
 */
void Siqi_SPI_Init(void);

/**
 * @brief Check the latched transfer fault.
 * @return 1 after a timeout until SPI initialization clears it, otherwise 0.
 */
uint8_t Siqi_SPI_HasError(void);

/**
 * @brief Exchange one byte.
 * @param[in] data Transmit byte.
 * @return The received byte. A timeout after 4,096 polls disables SPI1 and
 *     latches an error. Failed calls return 0, also a valid byte.
 */
uint8_t Siqi_SPI_Transfer(uint8_t data);

/**
 * @brief Write a byte buffer.
 * @param[in] data Source bytes, valid for the requested length.
 * @param[in] length Number of bytes to send.
 * @details Sends bytes in order until the first failure. A null pointer or
 *     zero length sends nothing.
 */
void Siqi_SPI_WriteBuffer(const uint8_t *data, uint16_t length);

#endif
