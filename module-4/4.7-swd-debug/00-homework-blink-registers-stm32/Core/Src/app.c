#include "app.h"
#include "stm32f4xx.h"   // register names: RCC, GPIOC, TIM2

#define LED_PIN    13u    // PC13, the Black Pill's LED: on when the pin is LOW
#define PERIOD_MS  500u   // time between two toggles

static uint32_t s_last_ms;   // TIM2 count at the last toggle

void app_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;   // clock for port C, or its registers ignore writes
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;    // clock for TIM2

    GPIOC->MODER &= ~(3u << (LED_PIN * 2));   // PC13 mode field (2 bits): clear...
    GPIOC->MODER |=  (1u << (LED_PIN * 2));   // ...then 01 = output

    TIM2->PSC = 16000u - 1u;    // 16 MHz / 16000 = 1 kHz: the counter counts milliseconds (up to 2^32, then 0)
    TIM2->EGR = TIM_EGR_UG;     // PSC is buffered: an update event loads it now
    TIM2->CR1 |= TIM_CR1_CEN;   // start counting
}

void app_loop(void)
{
    uint32_t now = TIM2->CNT;             // milliseconds since app_init()
    if (now - s_last_ms >= PERIOD_MS) {   // unsigned subtraction stays right across the wrap
        s_last_ms = now;
        GPIOC->ODR ^= (1u << LED_PIN);    // toggle the LED
    }
}
