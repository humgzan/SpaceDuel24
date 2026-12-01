#ifndef SIQI_SPI_H
#define SIQI_SPI_H
#include <stdint.h>
/* SPI1 master, mode from existing Siqi test: CKP=0, CKE=1, 8-bit. */
void Siqi_SPI_Init(void);
/* Blocking transfer; returns received (discardable) byte. */
uint8_t Siqi_SPI_Transfer(uint8_t data);
void Siqi_SPI_WriteBuffer(const uint8_t *data, uint16_t length);
#endif
