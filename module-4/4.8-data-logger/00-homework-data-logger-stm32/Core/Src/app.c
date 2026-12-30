#include <stdbool.h>
#include <stddef.h>  // NULL
#include <string.h>  // memcpy
#include "app.h"
#include "display.h"
#include "eeprom.h"
#include "i2c_bus.h"
#include "link.h"
#include "protocol.h"
#include "rtc_clock.h"
#include "settings.h"
#include "status.h"
#include "weather_sensor.h"

// 1 writes RTC_SET_TIME into the DS1307 at start-up. Flash once with 1 and a time a little ahead, then again with 0:
// the DS1307 keeps counting on its battery, and with 1 every reset would rewind it
#define RTC_SET_ON_BOOT 0
#define RTC_SET_TIME { .year = 2026, .month = 12, .day = 30, .hour = 14, .minute = 47, .second = 31 }

// The screen on a timer of its own, so the clock keeps ticking whatever the poll period: a frame every 200 ms plus its
// ~100 ms transfer is well under a second, so every second shows
#define DISPLAY_PERIOD_MS 200

static settings_t s_settings;                // the poll period and the Wi-Fi credentials
static settings_result_t s_settings_result;  // what settings_load() found: for the status line
static uint32_t s_last_poll_ms;
static uint32_t s_last_draw_ms;
static weather_t s_weather;  // the last reading, shown on every frame until the next poll
static bool s_weather_ok;

// true once every period_ms, without waiting: the loop keeps running in between.
// The unsigned subtraction stays right when HAL_GetTick() wraps to 0 after ~49.7 days.
static bool period_elapsed(uint32_t *last_ms, uint32_t period_ms)
{
    uint32_t now_ms = HAL_GetTick();  // ms since start, counted by the SysTick interrupt
    if (now_ms - *last_ms < period_ms) {
        return false;
    }
    *last_ms = now_ms;
    return true;
}

// The most important state first: errors, then missing credentials, then waiting for the ESP32
static system_status_t current_status(void)
{
    if (s_settings_result == SETTINGS_EEPROM_ERROR) {
        return STATUS_EEPROM_ERROR;
    }
    if (!s_weather_ok) {
        return STATUS_SENSOR_ERROR;
    }
    if (s_settings.wifi_ssid[0] == '\0') {
        return STATUS_NO_CREDS;
    }
    return STATUS_INIT;
}

// Item 8: the time and the reading go to the ESP32, one frame per poll
static void send_telemetry(void)
{
    rtc_time_t now;
    rtc_clock_read(&now);
    proto_telemetry_t msg = {
        .year = now.year,
        .month = now.month,
        .day = now.day,
        .hour = now.hour,
        .minute = now.minute,
        .second = now.second,
        .temp_tenths = s_weather.temp_tenths,
        .humidity_pct = s_weather.humidity_pct,
        .pressure_hpa = s_weather.pressure_hpa,
    };
    link_send(PROTO_MSG_TELEMETRY, &msg, sizeof msg);
}

// Item 6: the ESP32 asks at start. The answer is what settings_load() gave: the defaults when nothing was saved,
// and then an empty SSID tells the ESP32 there are no credentials
static void send_settings(void)
{
    proto_settings_t msg = { .poll_period_ms = s_settings.poll_period_ms };
    _Static_assert(sizeof msg.wifi_ssid == sizeof s_settings.wifi_ssid
                   && sizeof msg.wifi_password == sizeof s_settings.wifi_password,
                   "settings_t and proto_settings_t must hold strings of the same size");
    memcpy(msg.wifi_ssid, s_settings.wifi_ssid, sizeof msg.wifi_ssid);
    memcpy(msg.wifi_password, s_settings.wifi_password, sizeof msg.wifi_password);
    link_send(PROTO_MSG_SETTINGS, &msg, sizeof msg);
}

static void handle_frame(const uint8_t *frame)
{
    switch (frame[0]) {
    case PROTO_MSG_SETTINGS_GET:
        send_settings();
        break;
    default:
        break;  // the types only the STM32 sends; SETTINGS_SAVE and STATUS come in the next steps
    }
}

void app_init(I2C_HandleTypeDef *hi2c, UART_HandleTypeDef *huart)
{
    i2c_bus_clear(hi2c);  // first: every module below talks over I2C1
    display_init(hi2c);
    display_boot_animation();
    rtc_clock_init(hi2c);
#if RTC_SET_ON_BOOT
    const rtc_time_t set_time = RTC_SET_TIME;
    rtc_clock_set(&set_time);
#endif
    link_init(huart);
    eeprom_init(hi2c);
    s_settings_result = settings_load(&s_settings);
    weather_sensor_init(hi2c);
    s_weather_ok = weather_sensor_read(&s_weather);  // the first reading now, not one period later
    s_last_poll_ms = HAL_GetTick();
}

void app_loop(void)
{
    if (display_busy()) {
        return;  // a frame is going out by DMA and holds I2C1: the clock and the sensor wait their turn
    }
    // A frame from the ESP32 waits in link's slot while a screen frame is drawn and sent: up to ~140 ms
    // (display_show took 139 ms with the transfer blocking, step 1.9)
    uint8_t frame[PROTO_FRAME_MAX];
    if (link_receive(frame) > 0) {
        handle_frame(frame);
    }
    if (period_elapsed(&s_last_poll_ms, s_settings.poll_period_ms)) {
        s_weather_ok = weather_sensor_read(&s_weather);
        if (s_weather_ok) {
            send_telemetry();
        }
    }
    if (period_elapsed(&s_last_draw_ms, DISPLAY_PERIOD_MS)) {
        rtc_time_t now;
        rtc_clock_read(&now);
        display_show(&now, s_weather_ok ? &s_weather : NULL, current_status());
    }
}
