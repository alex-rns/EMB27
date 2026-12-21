#include "app.h"
#include <string.h>   // memcpy

#define ECHO_BUF_LEN 64   // the longest packet in one piece; a longer one comes back as two echoes

static uint8_t s_rx_buf[ECHO_BUF_LEN];   // the RX DMA writes the incoming bytes here
static uint8_t s_tx_buf[ECHO_BUF_LEN];   // the echo's copy: the TX DMA reads it while s_rx_buf takes the next packet

static void start_receive(UART_HandleTypeDef *huart)
{
  // The DMA fills s_rx_buf until the line stays quiet for one character time (IDLE) or the buffer is full;
  // then HAL calls HAL_UARTEx_RxEventCallback with the number of bytes
  HAL_UARTEx_ReceiveToIdle_DMA(huart, s_rx_buf, ECHO_BUF_LEN);
  // HAL would also call back at half buffer: off, we want whole packets only
  __HAL_DMA_DISABLE_IT(huart->hdmarx, DMA_IT_HT);
}

void app_init(UART_HandleTypeDef *huart)
{
  start_receive(huart);
}

// Called by HAL from the USART1 interrupt when a packet has arrived (size bytes in s_rx_buf).
// The echo starts right here, not in the main loop, so no time is lost before it goes back
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t size)
{
  memcpy(s_tx_buf, s_rx_buf, size);
  HAL_UART_Transmit_DMA(huart, s_tx_buf, size);   // returns at once, the TX DMA sends the bytes
  start_receive(huart);                           // ready for the next packet
}
