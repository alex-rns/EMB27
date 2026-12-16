#ifndef SPI_LINK_H
#define SPI_LINK_H

#include "main.h"   // SPI_HandleTypeDef, the SPI_CS pin

void spi_link_init(SPI_HandleTypeDef *hspi);
void spi_link_transfer(const uint8_t *tx, uint8_t *rx, uint16_t len);

#endif // SPI_LINK_H
