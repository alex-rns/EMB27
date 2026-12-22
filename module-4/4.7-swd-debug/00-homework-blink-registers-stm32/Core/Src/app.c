#include "app.h"
#include "stm32f4xx.h"   // register names: RCC, GPIOA, GPIOC, TIM2

#define LED_PIN      13u   // PC13, the Black Pill's LED: on when the pin is LOW
#define BTN_PIN      0u    // PA0, the KEY button to GND: reads 0 while pressed
#define DEBOUNCE_MS  50u   // ignore the contact bounce for this long after a change

static uint32_t s_period_ms = 1000u;   // time between two toggles, the button switches it
static uint32_t s_last_ms;       // TIM2 count at the last toggle
static uint32_t s_btn_pressed;   // the button's last accepted state
static uint32_t s_btn_ms;        // TIM2 count at the last accepted change

void app_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOCEN;   // clocks for ports A and C, or their registers ignore writes
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;                          // clock for TIM2

    GPIOC->MODER &= ~(3u << (LED_PIN * 2));   // PC13 mode field (2 bits): clear...
    GPIOC->MODER |=  (1u << (LED_PIN * 2));   // ...then 01 = output

    GPIOA->PUPDR |= (1u << (BTN_PIN * 2));    // PA0: 01 = pull-up (the pin is an input after reset)

    TIM2->PSC = 16000u - 1u;    // 16 MHz / 16000 = 1 kHz: the counter counts milliseconds (up to 2^32, then 0)
    TIM2->EGR = TIM_EGR_UG;     // PSC is buffered: an update event loads it now
    TIM2->CR1 |= TIM_CR1_CEN;   // start counting
}

void app_loop(void)
{
    uint32_t now = TIM2->CNT;   // milliseconds since app_init()

    uint32_t pressed = (GPIOA->IDR & (1u << BTN_PIN)) == 0u;
    if (pressed != s_btn_pressed && now - s_btn_ms >= DEBOUNCE_MS) {   // a change, not a bounce
        s_btn_pressed = pressed;
        s_btn_ms = now;
        if (pressed) {
            s_period_ms = (s_period_ms == 1000u) ? 200u : 1000u;   // slow <-> fast
        }
    }

    if (now - s_last_ms >= s_period_ms) {   // unsigned subtraction stays right across the wrap
        s_last_ms = now;
        GPIOC->ODR ^= (1u << LED_PIN);    // toggle the LED
    }
}
