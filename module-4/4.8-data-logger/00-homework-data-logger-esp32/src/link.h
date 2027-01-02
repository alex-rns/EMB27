#ifndef LINK_H
#define LINK_H

#include <stddef.h>
#include <stdint.h>

// The UART link to the STM32 (UART1, GPIO 17/18), framed as in protocol.h
void link_init(void);
void link_send(uint8_t req, const void *data, size_t data_len);
// Waits up to wait_ms for a frame, copies it into frame (PROTO_FRAME_MAX bytes) and returns its length;
// 0: nothing came, or a broken frame (logged)
size_t link_receive(uint8_t *frame, uint32_t wait_ms);

#endif
