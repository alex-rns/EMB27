#include "button.h"

#include "driver/gpio.h"
#include "esp_err.h"

#define BUTTON_GPIO 6   // KY-040 SW: shorts the pin to GND while pressed

static bool s_was_down = false;   // the level at the last read; button_init() takes the first one

void button_init(void)
{
    gpio_config_t config = {
        .pin_bit_mask = 1ULL << BUTTON_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,   // keeps the pin HIGH while the button is up
    };
    ESP_ERROR_CHECK(gpio_config(&config));
    s_was_down = gpio_get_level(BUTTON_GPIO) == 0;   // a button held at boot is not a press
}

// Call it every 20 ms. Contacts usually bounce for a few ms, shorter than the gap between two calls,
// so one press is seen once: the slow polling is the debounce
bool button_pressed(void)
{
    bool down = gpio_get_level(BUTTON_GPIO) == 0;
    bool pressed = down && !s_was_down;   // only the moment it goes down, not while it is held
    s_was_down = down;
    return pressed;
}
