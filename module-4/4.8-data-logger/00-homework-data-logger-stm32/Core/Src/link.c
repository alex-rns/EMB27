#include <string.h>  // memcpy
#include "link.h"
#include "protocol.h"

// The longest frame, 104 bytes, takes about 9 ms at 115200 baud (10 bits a byte with the start and stop bits)
#define TX_TIMEOUT_MS 20

// Line errors: a bit flipped by noise (NE), a broken stop bit (FE: the ESP32's TX pin floats while it resets),
// a byte that came before the last one was taken (ORE), parity (PE: not used, 8N1)
#define LINE_ERRORS (HAL_UART_ERROR_PE | HAL_UART_ERROR_NE | HAL_UART_ERROR_FE | HAL_UART_ERROR_ORE)

typedef struct {
    UART_HandleTypeDef *uart;
    uint8_t dma_buf[PROTO_FRAME_MAX];  // the DMA writes the incoming bytes here
    uint8_t frame[PROTO_FRAME_MAX];    // the last whole frame, waiting for the loop
    volatile uint16_t frame_len;       // 0: the slot is free; set by the interrupt, cleared by link_receive()
} link_t;

static link_t s_link;

// Receives up to the longest frame; the HAL calls back when the line goes quiet after a frame or the buffer fills
static void start_receive(void)
{
    // Can't fail here: HAL_BUSY comes only while a reception runs (every caller starts after it ended),
    // HAL_ERROR only for a NULL buffer or a zero size
    (void)HAL_UARTEx_ReceiveToIdle_DMA(s_link.uart, s_link.dma_buf, sizeof s_link.dma_buf);
}

void link_init(UART_HandleTypeDef *huart)
{
    s_link.uart = huart;
    start_receive();
}

void link_send(uint8_t req, const void *data, size_t data_len)
{
    uint8_t frame[PROTO_FRAME_MAX];
    size_t len = proto_frame_build(frame, req, data, data_len);

    // Blocking is fine: telemetry (14 bytes, 1.2 ms) once a poll period, the settings (104 bytes, 9 ms) on request
    HAL_UART_Transmit(s_link.uart, frame, (uint16_t)len, TX_TIMEOUT_MS);
}

size_t link_receive(uint8_t *frame)
{
    size_t len = s_link.frame_len;
    if (len == 0) {
        return 0;
    }
    memcpy(frame, s_link.frame, len);
    s_link.frame_len = 0;  // only now: until here the interrupt leaves s_link.frame alone
    return proto_frame_valid(frame, len) ? len : 0;
}

// From the USART2 interrupt (the line went quiet: the frame ended) or the DMA one (the buffer filled, or half of it)
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t size)
{
    if (huart != s_link.uart || HAL_UARTEx_GetRxEventType(huart) == HAL_UART_RXEVENT_HT) {
        return;  // half the buffer is not the end of a frame: the DMA goes on
    }
    if (s_link.frame_len == 0) {  // else the loop hasn't taken the last frame yet: this one is lost
        memcpy(s_link.frame, s_link.dma_buf, size);
        s_link.frame_len = size;
    }
    start_receive();  // in Normal mode the HAL has ended the reception
}

// In DMA mode the HAL ends the reception on any receive error (HAL_UART_IRQHandler: "if any error occurs in DMA mode
// reception, consider error as blocking"): with no restart here, the first broken byte would leave the link deaf
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart != s_link.uart) {
        return;
    }
    if ((huart->ErrorCode & ~LINE_ERRORS) == 0) {
        start_receive();  // the frame it hit is lost, as a wrong CRC would drop it; the next one comes whole
    }
    // Anything else (HAL_UART_ERROR_DMA) is a bug in the setup, not noise: the reception stays stopped
}
