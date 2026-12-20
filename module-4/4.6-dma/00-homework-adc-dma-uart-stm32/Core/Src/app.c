#include "app.h"
#include <stdio.h>   // snprintf

// The ADC converts every 156 ADC clocks (144 sampling + 12), about 51,000 samples/s at 8 MHz. With 64 places the DMA
// wraps around every ~1.25 ms, so its half/complete interrupts come ~1,600 times a second, not twice per sample
#define ADC_BUF_LEN 64

#define PRINT_PERIOD_MS 500   // twice a second: often enough to see a change, slow enough to read the console

static uint16_t s_adc_buf[ADC_BUF_LEN];   // the DMA writes each new result here, round and round (watch it in the debugger)
static char s_tx_buf[16];                 // static, not local: the DMA keeps reading it after Transmit_DMA has returned
static UART_HandleTypeDef *s_huart;
static uint32_t s_last_print_ms;

void app_init(ADC_HandleTypeDef *hadc, UART_HandleTypeDef *huart)
{
  s_huart = huart;
  // One call is enough: the ADC converts non-stop (continuous mode) and the DMA copies every result into s_adc_buf,
  // starting again at [0] after the last place (circular). HAL takes the buffer as uint32_t * even for 16-bit samples
  HAL_ADC_Start_DMA(hadc, (uint32_t *)s_adc_buf, ADC_BUF_LEN);
}

void app_loop(void)
{
  uint32_t now = HAL_GetTick();
  if (now - s_last_print_ms < PRINT_PERIOD_MS) {
    return;
  }
  s_last_print_ms = now;

  // One fresh sample as text, e.g. "1043\r\n". The DMA sends the bytes and the CPU goes on at once;
  // 6 bytes take ~0.5 ms at 115200, long done before the next call 500 ms later
  int len = snprintf(s_tx_buf, sizeof s_tx_buf, "%u\r\n", s_adc_buf[0]);
  HAL_UART_Transmit_DMA(s_huart, (uint8_t *)s_tx_buf, len);
}
