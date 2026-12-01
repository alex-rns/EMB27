#include "rgb_led.h"

#include <stdbool.h>

#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_timer.h"

#define LED_R_GPIO 15
#define LED_G_GPIO 16
#define LED_B_GPIO 17

#define ALARM_SWITCH_MS 250   // red and blue swap 4 times a second: reads as an alarm, both colours still visible

// The alarm, kept between rgb_led_update() calls
static struct {
    bool on;
    int64_t start_us;   // esp_timer time it started: the colour is counted from here
    int64_t end_us;     // when it stops
} s_alarm;

static void write_pins(rgb_color_t color)
{
    // color & RGB_GREEN gives 2, not 1: compare with 0 to get a plain 0 or 1 level
    ESP_ERROR_CHECK(gpio_set_level(LED_R_GPIO, (color & RGB_RED) != 0));
    ESP_ERROR_CHECK(gpio_set_level(LED_G_GPIO, (color & RGB_GREEN) != 0));
    ESP_ERROR_CHECK(gpio_set_level(LED_B_GPIO, (color & RGB_BLUE) != 0));
}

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
    s_alarm.on = false;   // or the next rgb_led_update() would paint over this colour
    write_pins(color);
}

void rgb_led_alarm(uint32_t duration_ms)
{
    s_alarm.on = true;
    s_alarm.start_us = esp_timer_get_time();   // microseconds since boot
    s_alarm.end_us = s_alarm.start_us + (int64_t)duration_ms * 1000;
}

void rgb_led_alarm_forever(void)
{
    s_alarm.on = true;
    s_alarm.start_us = esp_timer_get_time();
    s_alarm.end_us = INT64_MAX;   // never reached: 2^63 us is about 292,000 years
}

void rgb_led_update(void)
{
    if (!s_alarm.on) {
        return;
    }
    int64_t now_us = esp_timer_get_time();
    if (now_us >= s_alarm.end_us) {
        rgb_led_set(RGB_OFF);
        return;
    }
    // Whole ALARM_SWITCH_MS steps since the start: even ones red, odd ones blue
    int64_t steps = (now_us - s_alarm.start_us) / (ALARM_SWITCH_MS * 1000);
    write_pins(steps % 2 == 0 ? RGB_RED : RGB_BLUE);
}
