#include <string.h>
#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "protocol.h"

#define LINK_UART UART_NUM_1  // the link to the STM32; UART0 stays the USB log
#define LINK_TX_GPIO 17       // to the STM32's PA3 (USART2 RX)
#define LINK_RX_GPIO 18       // from the STM32's PA2 (USART2 TX)
#define LINK_BAUD 115200      // protocol.h: both sides must match
#define LINK_RX_BUF_SIZE 256  // the driver's receive buffer: more than two of the longest frames
#define FRAME_GAP_MS 20       // a pause this long ends a frame (a whole frame comes in one piece)

static const char *TAG = "logger";

static void link_init(void)
{
    // 8 data bits, no parity, 1 stop bit (8N1); the fields left out stay 0: no flow control, the default clock
    uart_config_t uart = {
        .baud_rate = LINK_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
    };
    ESP_ERROR_CHECK(uart_driver_install(LINK_UART, LINK_RX_BUF_SIZE, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(LINK_UART, &uart));
    ESP_ERROR_CHECK(uart_set_pin(LINK_UART, LINK_TX_GPIO, LINK_RX_GPIO, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
}

// Waits for a frame: the bytes from the first one up to a pause of FRAME_GAP_MS. Returns how many came
static size_t read_frame(uint8_t *buf, size_t size)
{
    uart_read_bytes(LINK_UART, buf, 1, portMAX_DELAY);  // sleeps until the first byte
    size_t len = 1;
    while (len < size && uart_read_bytes(LINK_UART, &buf[len], 1, pdMS_TO_TICKS(FRAME_GAP_MS)) == 1) {
        len++;
    }
    return len;
}

static void handle_telemetry(const uint8_t *data)
{
    proto_telemetry_t t;
    memcpy(&t, data, sizeof t);  // into an aligned struct: the frame's bytes may sit at any address
    ESP_LOGI(TAG, "telemetry %04u-%02u-%02u %02u:%02u:%02u  %.1f C  %u %%  %u hPa", t.year, t.month, t.day, t.hour,
             t.minute, t.second, t.temp_tenths / 10.0, t.humidity_pct, t.pressure_hpa);
}

void app_main(void)
{
    uint8_t frame[PROTO_FRAME_MAX];

    link_init();
    while (1) {
        size_t len = read_frame(frame, sizeof frame);
        if (!proto_frame_valid(frame, len)) {
            ESP_LOGW(TAG, "dropped %u bytes starting with 0x%02X: wrong type, length or CRC", (unsigned)len, frame[0]);
            continue;
        }
        if (frame[0] == PROTO_MSG_TELEMETRY) {
            handle_telemetry(&frame[1]);
        }
    }
}
