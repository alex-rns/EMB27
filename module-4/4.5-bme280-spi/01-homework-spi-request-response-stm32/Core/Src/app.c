#include "app.h"
#include "spi_link.h"

// One request a second: slow enough to read the ESP32's log, which prints every request
#define EXCHANGE_PERIOD_MS 1000
// The slave builds its reply and queues it after the request; its log line takes a few ms, 10 ms leave a margin.
// Blocks the loop for these 10 ms once a second
#define REPLY_WAIT_MS 10
#define FRAME_LEN 6

static uint32_t s_last_exchange_ms;   // HAL_GetTick() at the last exchange
static uint8_t s_seq;                 // changes every frame, so each request differs from the one before
static uint8_t s_rx[FRAME_LEN];       // the slave's reply to the last request (watch it in the debugger)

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

  uint8_t request[FRAME_LEN] = {0xA5, s_seq, 0x01, 0x02, 0x03, 0x5A};   // dummy request between two markers
  uint8_t dummy[FRAME_LEN] = {0};                                         // only clocks the reply out

  spi_link_transfer(request, s_rx, FRAME_LEN);   // the slave answers zeros here: it hasn't seen the request yet
  HAL_Delay(REPLY_WAIT_MS);
  spi_link_transfer(dummy, s_rx, FRAME_LEN);     // now s_rx gets the reply to this request
  s_seq++;
}
