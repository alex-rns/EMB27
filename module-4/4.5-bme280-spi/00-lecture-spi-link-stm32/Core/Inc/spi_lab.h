#ifndef SPI_LAB_H
#define SPI_LAB_H

#include "main.h"

// SPI1 configured in CubeMX: slave, full duplex, 8-bit, Mode 0, NSS hardware input.
// PA8 configured as GPIO_Output, label READY (active high).
// Call spi_lab_start() ONCE after MX_SPI1_Init() in main().
// Call spi_lab_poll() repeatedly from while (1) in main().
void spi_lab_start(void);
void spi_lab_poll(void);

#endif
