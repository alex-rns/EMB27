#include "link.h"
#include "protocol.h"

// The longest frame, 104 bytes, takes about 9 ms at 115200 baud (10 bits a byte with the start and stop bits)
#define TX_TIMEOUT_MS 20

static UART_HandleTypeDef *s_uart;

void link_init(UART_HandleTypeDef *huart)
{
    s_uart = huart;
}

void link_send(uint8_t req, const void *data, size_t data_len)
{
    uint8_t frame[PROTO_FRAME_MAX];
    size_t len = proto_frame_build(frame, req, data, data_len);

    // Blocking is fine: a telemetry frame is 14 bytes, 1.2 ms, once a poll period
    HAL_UART_Transmit(s_uart, frame, (uint16_t)len, TX_TIMEOUT_MS);
}
