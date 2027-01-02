#include <string.h>
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "wifi.h"

// The ESP32's own network, for the settings page. WPA2, not open: the page shows the home network's password.
// WPA2 wants 8 to 63 characters
#define AP_SSID "data-logger"
#define AP_PASSWORD "logger-setup"
#define AP_CHANNEL 1      // where it starts; once the STA joins a router, the AP moves to the router's channel
#define AP_MAX_CLIENTS 2  // a phone and a laptop

static const char *TAG = "wifi";
static volatile wifi_state_t s_state;  // written by the event task and by wifi_connect(), read by app_main

// Runs in the default event loop's task, not in app_main's
static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        const wifi_event_sta_disconnected_t *e = data;
        // The reason, from esp_wifi_types_generic.h: 201 no such network, 15 or 204 most likely a wrong password
        ESP_LOGW(TAG, "not connected, reason %u", e->reason);
        s_state = WIFI_STATE_FAILED;
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *e = data;
        ESP_LOGI(TAG, "connected, IP " IPSTR, IP2STR(&e->ip_info.ip));
        s_state = WIFI_STATE_CONNECTED;
    }
}

void wifi_init(void)
{
    // The Wi-Fi driver keeps its calibration data in NVS. A partition that is full or was written by another
    // ESP-IDF version has to be wiped first: the two cases nvs_flash_init() names for it
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    ESP_ERROR_CHECK(esp_netif_init());  // the TCP/IP stack
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_ap();  // 192.168.4.1, with a DHCP server that hands out addresses
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));  // the credentials live in the STM32's EEPROM only
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, on_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, NULL));

    wifi_config_t ap = {
        .ap = {
            .ssid = AP_SSID,
            .password = AP_PASSWORD,
            .channel = AP_CHANNEL,
            .authmode = WIFI_AUTH_WPA2_PSK,
            .max_connection = AP_MAX_CLIENTS,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_LOGI(TAG, "AP \"%s\" is up, the page will be at 192.168.4.1", AP_SSID);
}

void wifi_connect(const char *ssid, const char *password)
{
    wifi_config_t sta = { 0 };
    // The fields hold 32 and 64 bytes; a full-length SSID or password fills its field with no '\0', which the driver
    // accepts
    memcpy(sta.sta.ssid, ssid, strnlen(ssid, sizeof sta.sta.ssid));
    memcpy(sta.sta.password, password, strnlen(password, sizeof sta.sta.password));

    s_state = WIFI_STATE_CONNECTING;
    ESP_LOGI(TAG, "joining \"%s\"", ssid);
    esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &sta);
    if (err == ESP_OK) {
        err = esp_wifi_connect();
    }
    if (err != ESP_OK) {
        // e.g. ESP_ERR_WIFI_PASSWORD: the driver rejects the password. Item 9's error: the user fixes it on the page
        ESP_LOGW(TAG, "can't try \"%s\": %s", ssid, esp_err_to_name(err));
        s_state = WIFI_STATE_FAILED;
    }
}

wifi_state_t wifi_state(void)
{
    return s_state;
}
