#include <string.h>
#include "esp_log.h"
#include "crc8.h"
#include "protocol.h"

static const char *TAG = "logger";

void app_main(void)
{
    // The standard check of a CRC variant: CRC-8/SMBUS gives 0xF4, as on the STM32. Both boards must agree,
    // or every frame fails its CRC
    const char *check = "123456789";
    ESP_LOGI(TAG, "crc8(\"%s\") = 0x%02X, expected 0xF4", check, crc8((const uint8_t *)check, strlen(check)));
}
