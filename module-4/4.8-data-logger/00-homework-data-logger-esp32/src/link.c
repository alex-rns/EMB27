#include "link.h"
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

static const char *TAG = "link";

void link_init(void)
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

void link_send(uint8_t req, const void *data, size_t data_len)
{
    uint8_t frame[PROTO_FRAME_MAX];
    size_t len = proto_frame_build(frame, req, data, data_len);

    // With no TX buffer in the driver this returns once the bytes are in the 128-byte hardware FIFO: any frame fits
    uart_write_bytes(LINK_UART, frame, len);
}

size_t link_receive(uint8_t *frame, uint32_t wait_ms)
{
    if (uart_read_bytes(LINK_UART, frame, 1, pdMS_TO_TICKS(wait_ms)) != 1) {
        return 0;  // nothing came: the task slept all this time
    }
    size_t len = 1;
    while (len < PROTO_FRAME_MAX && uart_read_bytes(LINK_UART, &frame[len], 1, pdMS_TO_TICKS(FRAME_GAP_MS)) == 1) {
        len++;
    }
    if (!proto_frame_valid(frame, len)) {
        ESP_LOGW(TAG, "dropped %u bytes starting with 0x%02X: wrong type, length or CRC", (unsigned)len, frame[0]);
        return 0;
    }
    return len;
}
