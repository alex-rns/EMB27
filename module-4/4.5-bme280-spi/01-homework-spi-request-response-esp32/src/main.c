#include <stdint.h>

#include "driver/gpio.h"
#include "driver/spi_slave.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"

// The lecture's wires; as a slave the ESP32 drives only MISO, the STM32 master drives SCLK, MOSI and CS
#define PIN_SCLK   GPIO_NUM_12
#define PIN_MOSI   GPIO_NUM_11
#define PIN_MISO   GPIO_NUM_13
#define PIN_CS     GPIO_NUM_10

#define FRAME_LEN  6

static const char *TAG = "SPI_SLAVE";

static void init_spi(void) {
    spi_bus_config_t bus = {
        .mosi_io_num = PIN_MOSI,
        .miso_io_num = PIN_MISO,
        .sclk_io_num = PIN_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };
    spi_slave_interface_config_t slave = {
        .spics_io_num = PIN_CS,   // the slave takes part only while the master holds CS low
        .mode = 0,                // CPOL=0, CPHA=0, the same as the STM32's SPI1
        .queue_size = 1,
    };
    ESP_ERROR_CHECK(spi_slave_initialize(SPI2_HOST, &bus, &slave, SPI_DMA_DISABLED));
}

void app_main(void) {
    init_spi();
    ESP_LOGI(TAG, "Slave ready, waiting for the master.");

    uint8_t tx[FRAME_LEN] = {0x5A, 0x11, 0x22, 0x33, 0x44, 0xA5};   // dummy reply, the same every time
    uint8_t rx[FRAME_LEN];

    while (1) {
        spi_slave_transaction_t t = {
            .length = FRAME_LEN * 8,   // in bits, not bytes
            .tx_buffer = tx,
            .rx_buffer = rx,
        };
        // Waits until the master has clocked a transfer: tx goes out on MISO while MOSI fills rx
        spi_slave_transmit(SPI2_HOST, &t, portMAX_DELAY);
        ESP_LOGI(TAG, "RX %u bits: %02X %02X %02X %02X %02X %02X", (unsigned)t.trans_len,
                 rx[0], rx[1], rx[2], rx[3], rx[4], rx[5]);
    }
}
