#include "app.h"

// The ADC converts every 156 ADC clocks (144 sampling + 12), about 51,000 samples/s at 8 MHz. With 64 places the DMA
// wraps around every ~1.25 ms, so its half/complete interrupts come ~1,600 times a second, not twice per sample
#define ADC_BUF_LEN 64

static uint16_t s_adc_buf[ADC_BUF_LEN];   // the DMA writes each new result here, round and round (watch it in the debugger)

void app_init(ADC_HandleTypeDef *hadc)
{
  // One call is enough: the ADC converts non-stop (continuous mode) and the DMA copies every result into s_adc_buf,
  // starting again at [0] after the last place (circular). HAL takes the buffer as uint32_t * even for 16-bit samples
  HAL_ADC_Start_DMA(hadc, (uint32_t *)s_adc_buf, ADC_BUF_LEN);
}
