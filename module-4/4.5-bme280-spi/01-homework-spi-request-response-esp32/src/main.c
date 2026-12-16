#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sindle_data_tr.hpp"

// ESP32-S3 DevKitC-1: edit pins if they conflict with your board wiring.
#define PIN_SCLK   GPIO_NUM_12
#define PIN_MOSI   GPIO_NUM_11
#define PIN_MISO   GPIO_NUM_13
#define PIN_CS     GPIO_NUM_10
#define PIN_READY  GPIO_NUM_9  // From STM32 PA8 (high = SPI transfer armed)

#define FRAME_LEN  6
#define MAGIC_REQ  0xA5
#define MAGIC_RSP  0x5A

static const char *TAG = "SPI_MASTER";
static spi_device_handle_t s_dev;

static uint8_t checksum(const uint8_t *p) {
    return (uint8_t)(p[0] ^ p[1] ^ p[2] ^ p[3]);
}

static bool valid_reply(const uint8_t *p) {
    return p[0] == MAGIC_RSP && p[4] == checksum(p) && p[5] == 0xA5;
}

static void init_spi(void) {
    gpio_config_t ready = {
        .pin_bit_mask = 1ULL << PIN_READY,
        .mode = GPIO_MODE_INPUT,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&ready));

    spi_bus_config_t bus = {
        .mosi_io_num = PIN_MOSI,
        .miso_io_num = PIN_MISO,
        .sclk_io_num = PIN_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = FRAME_LEN,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_DISABLED));

    spi_device_interface_config_t dev = {
        .clock_speed_hz = 100 * 1000, // 100 kHz to start
        .mode = 0,                    // CPOL=0, CPHA=0
        .spics_io_num = PIN_CS,       // driver manages NSS/CS
        .queue_size = 1,
    };
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev, &s_dev));
}

static bool wait_ready(int timeout_ms) {
    for (int i = 0; i < timeout_ms; ++i) {
        if (gpio_get_level(PIN_READY)) return true;
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    return false;
}

static void spi_lab_run()
{    
    ESP_LOGI(TAG, "Start. Connect GND, SCLK, MOSI, MISO, CS and READY.");
    ESP_LOGI(TAG, "Slave replies to the PREVIOUS request (one-transfer latency).");

    uint8_t seq = 0;
    while (true) {
        if (!wait_ready(2000)) {
            ESP_LOGW(TAG, "READY timeout. Check STM32 SPI, PA8, GND and power.");
            vTaskDelay(pdMS_TO_TICKS(500));
            continue;
        }
        uint8_t tx[FRAME_LEN] = {MAGIC_REQ, 0x01, seq, (uint8_t)(20 + seq % 30), 0, 0x5A};
        uint8_t rx[FRAME_LEN] = {0};
        tx[4] = checksum(tx);

        spi_transaction_t t = {0};
        t.length = FRAME_LEN * 8;
        t.tx_buffer = tx;
        t.rx_buffer = rx;
        esp_err_t err = spi_device_transmit(s_dev, &t);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "SPI failed: %s", esp_err_to_name(err));
        } else if (valid_reply(rx)) {
            ESP_LOGI(TAG, "TX seq=%u value=%u | RX previous seq=%u status=%u echoed=%u",
                     seq, tx[3], rx[2], rx[1], rx[3]);
        } else {
            ESP_LOGW(TAG, "TX seq=%u | RX invalid: %02X %02X %02X %02X %02X %02X",
                     seq, rx[0],rx[1],rx[2],rx[3],rx[4],rx[5]);
        }
        ++seq;
        vTaskDelay(pdMS_TO_TICKS(250)); // give slave time to process/re-arm
    }
}
void app_main(void) {
    init_spi();
    spi_lab_run();
    //app_single(&s_dev);
}
