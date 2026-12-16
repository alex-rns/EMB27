#include "app.h"
#include "spi_link.h"

// One exchange a second: slow enough to read the ESP32's log, which prints every frame it receives
#define EXCHANGE_PERIOD_MS 1000
#define FRAME_LEN 6

static uint32_t s_last_exchange_ms;   // HAL_GetTick() at the last exchange
static uint8_t s_seq;                 // changes every frame, so each request differs from the one before
static uint8_t s_rx[FRAME_LEN];       // the slave's reply from the last exchange (watch it in the debugger)

void app_init(SPI_HandleTypeDef *hspi)
{
  spi_link_init(hspi);
}

void app_loop(void)
{
  // Unsigned subtraction stays right when the ms counter wraps around (after ~49 days)
  if (HAL_GetTick() - s_last_exchange_ms < EXCHANGE_PERIOD_MS)
  {
    return;
  }
  s_last_exchange_ms = HAL_GetTick();

  uint8_t tx[FRAME_LEN] = {0xA5, s_seq, 0x01, 0x02, 0x03, 0x5A};   // dummy request between two markers
  spi_link_transfer(tx, s_rx, FRAME_LEN);
  s_seq++;
}
