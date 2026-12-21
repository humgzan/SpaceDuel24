/**
 * @file spi.h
 * @brief SPI1 master with a latched timeout. Public interface.
 * @details See the paired source for hardware behavior and timing.
 * @note AI-assisted documentation and refactoring. See docs/contributions.md.
 */
#ifndef SIQI_SPI_H
#define SIQI_SPI_H
#include <stdint.h>
/* SPI1 master, mode from existing Siqi test: CKP=0, CKE=1, 8-bit. */
/**
 * @brief Configure the SPI1 master.
 * @details Configures SPI1 as an 8-bit master with CKP = 0 and CKE = 1. Clears the error
 *         flag.
 */
void Siqi_SPI_Init(void);
/* A timeout latches until Init. Check after drawing, before trusting the
 * returned byte (zero is also a valid byte). Reinitialize LCD and redraw. */
/**
 * @brief Check the latched transfer fault.
 * @return 1 after a timeout until SPI initialization clears it, otherwise 0.
 */
uint8_t Siqi_SPI_HasError(void);

/**
 * @brief Exchange one byte.
 * @param[in] data Transmit byte.
 * @return the received byte. A timeout after 4,096 polls disables SPI1 and latches an
 *         error. Failed calls return 0, also a valid byte.
 */
uint8_t Siqi_SPI_Transfer(uint8_t data);

/**
 * @brief Write a byte buffer.
 * @param[in] data Source bytes, valid for the requested length.
 * @param[in] length Number of bytes to send.
 * @details Sends bytes in order until the first failure. A null pointer or zero length sends
 *         nothing.
 */
void Siqi_SPI_WriteBuffer(const uint8_t *data, uint16_t length);
#endif
