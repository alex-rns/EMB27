#include "spi_link.h"

// A frame of a few bytes at 8 Mbit/s takes microseconds; the timeout only keeps a stuck transfer from hanging the loop
#define SPI_TIMEOUT_MS 10

static SPI_HandleTypeDef *s_hspi;

void spi_link_init(SPI_HandleTypeDef *hspi)
{
  s_hspi = hspi;
}

void spi_link_transfer(const uint8_t *tx, uint8_t *rx, uint16_t len)
{
  HAL_GPIO_WritePin(SPI_CS_GPIO_Port, SPI_CS_Pin, GPIO_PIN_RESET);   // software CS: the slave takes part from here
  HAL_SPI_TransmitReceive(s_hspi, tx, rx, len, SPI_TIMEOUT_MS);      // full duplex: every 8 clocks a byte out, a byte in
  HAL_GPIO_WritePin(SPI_CS_GPIO_Port, SPI_CS_Pin, GPIO_PIN_SET);     // returns after the last clock, so CS ends the frame
}
