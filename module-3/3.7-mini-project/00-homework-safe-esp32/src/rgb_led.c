#include "rgb_led.h"

#include "driver/gpio.h"
#include "esp_err.h"

#define LED_R_GPIO 15
#define LED_G_GPIO 16
#define LED_B_GPIO 17

void rgb_led_init(void)
{
    gpio_config_t config = {
        .pin_bit_mask = (1ULL << LED_R_GPIO) | (1ULL << LED_G_GPIO) | (1ULL << LED_B_GPIO),
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_ERROR_CHECK(gpio_config(&config));
    rgb_led_set(RGB_OFF);
}

void rgb_led_set(rgb_color_t color)
{
    // color & RGB_GREEN gives 2, not 1: compare with 0 to get a plain 0 or 1 level
    ESP_ERROR_CHECK(gpio_set_level(LED_R_GPIO, (color & RGB_RED) != 0));
    ESP_ERROR_CHECK(gpio_set_level(LED_G_GPIO, (color & RGB_GREEN) != 0));
    ESP_ERROR_CHECK(gpio_set_level(LED_B_GPIO, (color & RGB_BLUE) != 0));
}
