#ifndef LINK_H
#define LINK_H

#include <stddef.h>
#include <stdint.h>
#include "stm32f4xx_hal.h"

// The UART link to the ESP32 (USART2, PA2/PA3), framed as in protocol.h
void link_init(UART_HandleTypeDef *huart);                       // starts receiving
void link_send(uint8_t req, const void *data, size_t data_len);  // blocks while the frame goes out
// Copies a received frame into frame (PROTO_FRAME_MAX bytes) and returns its length; 0: none, or a broken one
size_t link_receive(uint8_t *frame);

#endif
