#include "app.h"
#include <stdio.h>   // snprintf

// The ADC converts every 156 ADC clocks (144 sampling + 12), about 51,000 samples/s at 8 MHz. With 64 places the DMA
// wraps around every ~1.25 ms, so its half/complete interrupts come ~1,600 times a second, not twice per sample
#define ADC_BUF_LEN 64

#define ADC_MAX_RAW 4095   // 12 bits: the ADC gives 0..4095
#define VREF_MV 3300       // the voltage that reads as 4095: VDDA, the board's 3.3 V (assumed, not measured)

#define PRINT_PERIOD_MS 500   // twice a second: often enough to see a change, slow enough to read the console

typedef struct {
  uint16_t min, max, avg;   // raw ADC units, 0..4095
} scope_t;

static uint16_t s_adc_buf[ADC_BUF_LEN];   // the DMA writes each new result here, round and round (watch it in the debugger)
static char s_tx_buf[64];                 // static, not local: the DMA keeps reading it after Transmit_DMA has returned
static UART_HandleTypeDef *s_huart;
static uint32_t s_last_print_ms;

void app_init(ADC_HandleTypeDef *hadc, UART_HandleTypeDef *huart)
{
  s_huart = huart;
  // One call is enough: the ADC converts non-stop (continuous mode) and the DMA copies every result into s_adc_buf,
  // starting again at [0] after the last place (circular). HAL takes the buffer as uint32_t * even for 16-bit samples
  HAL_ADC_Start_DMA(hadc, (uint32_t *)s_adc_buf, ADC_BUF_LEN);
}

// The optional oscilloscope: the lowest, highest and average of the 64 samples in s_adc_buf (~1.25 ms of signal).
// The DMA keeps writing while we read, so a few samples are newer than the rest: fine for min/max/average
static scope_t scope_measure(void)
{
  scope_t scope = { .min = ADC_MAX_RAW, .max = 0 };
  uint32_t sum = 0;
  for (int i = 0; i < ADC_BUF_LEN; i++) {
    uint16_t v = s_adc_buf[i];
    if (v < scope.min) { scope.min = v; }
    if (v > scope.max) { scope.max = v; }
    sum += v;
  }
  scope.avg = sum / ADC_BUF_LEN;
  return scope;
}

static unsigned raw_to_mv(unsigned raw)
{
  return raw * VREF_MV / ADC_MAX_RAW;   // multiply first: 4095 * 3300 still fits in 32 bits, and no fraction is lost
}

void app_loop(void)
{
  uint32_t now = HAL_GetTick();
  if (now - s_last_print_ms < PRINT_PERIOD_MS) {
    return;
  }
  s_last_print_ms = now;

  // One fresh sample and the oscilloscope's numbers in one line, e.g. "raw=1035 Vmin=790 Vmax=860 Vpp=70 Vavg=825 mV".
  // One line, one transfer: a second Transmit_DMA while the first runs would return HAL_BUSY. ~50 bytes take ~4.3 ms
  // at 115200, long done before the next call 500 ms later
  scope_t scope = scope_measure();
  int len = snprintf(s_tx_buf, sizeof s_tx_buf, "raw=%u Vmin=%u Vmax=%u Vpp=%u Vavg=%u mV\r\n", s_adc_buf[0],
                     raw_to_mv(scope.min), raw_to_mv(scope.max), raw_to_mv(scope.max - scope.min),
                     raw_to_mv(scope.avg));
  HAL_UART_Transmit_DMA(s_huart, (uint8_t *)s_tx_buf, len);
}
