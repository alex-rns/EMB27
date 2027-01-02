#include <inttypes.h>  // PRIu32
#include <stdbool.h>
#include <string.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"  // xTaskGetTickCount
#include "link.h"
#include "protocol.h"
#include "wifi.h"

// Until the STM32 answers, ask again this often: it may still be starting (its boot animation takes ~2 s),
// or a frame got lost
#define SETTINGS_RETRY_MS 1000

// The Wi-Fi state goes to the STM32 this often: a new result reaches it within this long, and after its own reset
// (it has forgotten the state and can't ask) its status line says "Init" for at most this long
#define STATUS_PERIOD_MS 5000

// Step 2.4, until the settings page of stage 3: an STM32 with no credentials saved gets these
#define TEST_POLL_PERIOD_MS 2000
#define TEST_WIFI_SSID "test-ssid"
#define TEST_WIFI_PASSWORD "test-password"

static const char *TAG = "logger";
static proto_settings_t s_settings;  // from the STM32: the Wi-Fi credentials for stage 3
static bool s_have_settings;
static TickType_t s_last_ask;     // when the settings were last asked for
static TickType_t s_last_report;  // when the Wi-Fi state last went to the STM32

static void handle_telemetry(const uint8_t *data)
{
    proto_telemetry_t t;
    memcpy(&t, data, sizeof t);  // into an aligned struct: the frame's bytes may sit at any address
    ESP_LOGI(TAG, "telemetry %04u-%02u-%02u %02u:%02u:%02u  %.1f C  %u %%  %u hPa", t.year, t.month, t.day, t.hour,
             t.minute, t.second, t.temp_tenths / 10.0, t.humidity_pct, t.pressure_hpa);
}

static void save_test_settings(void)
{
    const proto_settings_t s = {
        .poll_period_ms = TEST_POLL_PERIOD_MS,
        .wifi_ssid = TEST_WIFI_SSID,  // the rest of the array is zeros
        .wifi_password = TEST_WIFI_PASSWORD,
    };
    ESP_LOGI(TAG, "saving test settings on the STM32: poll every %d ms, Wi-Fi \"%s\"", TEST_POLL_PERIOD_MS,
             TEST_WIFI_SSID);
    link_send(PROTO_MSG_SETTINGS_SAVE, &s, sizeof s);
    wifi_connect(TEST_WIFI_SSID, TEST_WIFI_PASSWORD);  // what the page will do with what the user typed
}

// Item 9: tell the STM32 whether the ESP32 joined the home network
static void report_wifi(void)
{
    proto_status_t status;
    switch (wifi_state()) {
    case WIFI_STATE_CONNECTED:
        status.code = PROTO_CODE_OK;
        break;
    case WIFI_STATE_FAILED:
        status.code = PROTO_CODE_WIFI_FAILED;
        break;
    default:
        return;  // no result yet: the STM32 keeps showing "Init"
    }
    link_send(PROTO_MSG_STATUS, &status, sizeof status);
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
    if (s_settings.wifi_ssid[0] == '\0') {
        save_test_settings();
    } else {
        wifi_connect(s_settings.wifi_ssid, s_settings.wifi_password);
    }
}

static void handle_status(const uint8_t *data)
{
    static const char *const CODE_TEXT[] = {
        [PROTO_CODE_OK] = "OK",
        [PROTO_CODE_WIFI_FAILED] = "Wi-Fi failed",
        [PROTO_CODE_SENSOR_FAILED] = "sensor failed",
        [PROTO_CODE_EEPROM_FAILED] = "EEPROM failed",
        [PROTO_CODE_BAD_SETTINGS] = "bad settings",
    };
    uint8_t code = data[0];  // proto_status_t is this one byte
    ESP_LOGI(TAG, "STM32 status: %s", code < sizeof CODE_TEXT / sizeof CODE_TEXT[0] ? CODE_TEXT[code] : "unknown");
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
    wifi_init();
    ask_for_settings();  // item 6: at start the ESP32 takes the settings from the STM32
    while (1) {
        if (!s_have_settings && xTaskGetTickCount() - s_last_ask >= pdMS_TO_TICKS(SETTINGS_RETRY_MS)) {
            ask_for_settings();
        }
        if (xTaskGetTickCount() - s_last_report >= pdMS_TO_TICKS(STATUS_PERIOD_MS)) {
            s_last_report = xTaskGetTickCount();
            report_wifi();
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
        case PROTO_MSG_STATUS:
            handle_status(&frame[1]);
            break;
        default:
            break;  // the types only the ESP32 sends
        }
    }
}
