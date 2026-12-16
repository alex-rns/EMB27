
#ifndef SINGLE_DATA_TR
#define SINGLE_DATA_TR
#include "stdint.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

char* TAG2 = "";

    typedef struct {
        uint16_t rand;
        uint32_t long_rand;
        uint16_t sum;
        uint16_t  seq_num;
        uint16_t reverse_rand;
    } Data;

    void app_single(spi_device_handle_t* spi)
    {
        //spi_init();

        uint8_t seq = 0;

        while (1)
        {
            // 1. Send seq_num
            spi_transaction_t tx = {0};

            tx.length = 8;
            tx.tx_buffer = &seq;

            ESP_ERROR_CHECK(
                spi_device_transmit(*spi, &tx)
            );

            // 2. Give the STM32 time to prepare the reply
            vTaskDelay(pdMS_TO_TICKS(10));

            // 3. Read the struct
            Data data = {0};
            uint8_t dummy[sizeof(Data)] = {0};

            spi_transaction_t rx = {0};

            rx.length = sizeof(Data) * 8;
            rx.tx_buffer = dummy;
            rx.rx_buffer = &data;

           if (spi_device_transmit(*spi, &rx) == ESP_OK)
           {
                // 4. Print the result
                ESP_LOGI("", "SEQ: %x", data.seq_num);
                ESP_LOGI("", "RAND: %x", data.rand);
                ESP_LOGI("", "LONG RAND: %x", (unsigned long)data.long_rand);
                ESP_LOGI("", "SUM: %x", data.sum);
                ESP_LOGI("", "REVERSE: %x", data.reverse_rand);
                ESP_LOGI("", "-------------------------------------");

                seq++;
           }
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }


#endif