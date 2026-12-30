#include <inttypes.h>  // PRIu32
#include <stdbool.h>
#include <string.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"  // xTaskGetTickCount
#include "link.h"
#include "protocol.h"

// Until the STM32 answers, ask again this often: it may still be starting (its boot animation takes ~2 s),
// or a frame got lost
#define SETTINGS_RETRY_MS 1000

static const char *TAG = "logger";
static proto_settings_t s_settings;  // from the STM32: the Wi-Fi credentials for stage 3
static bool s_have_settings;
static TickType_t s_last_ask;  // when the settings were last asked for

static void handle_telemetry(const uint8_t *data)
{
    proto_telemetry_t t;
    memcpy(&t, data, sizeof t);  // into an aligned struct: the frame's bytes may sit at any address
    ESP_LOGI(TAG, "telemetry %04u-%02u-%02u %02u:%02u:%02u  %.1f C  %u %%  %u hPa", t.year, t.month, t.day, t.hour,
             t.minute, t.second, t.temp_tenths / 10.0, t.humidity_pct, t.pressure_hpa);
}

static void handle_settings(const uint8_t *data)
{
    memcpy(&s_settings, data, sizeof s_settings);
    // The strings come from the wire: end them here, whatever came
    s_settings.wifi_ssid[sizeof s_settings.wifi_ssid - 1] = '\0';
    s_settings.wifi_password[sizeof s_settings.wifi_password - 1] = '\0';
    s_have_settings = true;
    ESP_LOGI(TAG, "settings: poll every %" PRIu32 " ms, Wi-Fi \"%s\"%s", s_settings.poll_period_ms,
             s_settings.wifi_ssid, s_settings.wifi_ssid[0] == '\0' ? " (no credentials yet)" : "");
}

static void ask_for_settings(void)
{
    ESP_LOGI(TAG, "asking the STM32 for the settings");
    link_send(PROTO_MSG_SETTINGS_GET, NULL, 0);
    s_last_ask = xTaskGetTickCount();
}

void app_main(void)
{
    uint8_t frame[PROTO_FRAME_MAX];

    link_init();
    ask_for_settings();  // item 6: at start the ESP32 takes the settings from the STM32
    while (1) {
        if (!s_have_settings && xTaskGetTickCount() - s_last_ask >= pdMS_TO_TICKS(SETTINGS_RETRY_MS)) {
            ask_for_settings();
        }
        if (link_receive(frame, SETTINGS_RETRY_MS) == 0) {
            continue;
        }
        switch (frame[0]) {
        case PROTO_MSG_TELEMETRY:
            handle_telemetry(&frame[1]);
            break;
        case PROTO_MSG_SETTINGS:
            handle_settings(&frame[1]);
            break;
        default:
            break;  // STATUS comes in step 2.5
        }
    }
}
