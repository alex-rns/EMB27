#include "crc8.h"

#define CRC8_POLY 0x07  // x^8 + x^2 + x + 1

uint8_t crc8(const uint8_t *data, size_t len)
{
    uint8_t crc = 0;

    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; bit++) {
            // Shift the top bit out; when it was 1, the polynomial "subtracts" (XOR) from what is left
            crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ CRC8_POLY) : (uint8_t)(crc << 1);
        }
    }
    return crc;
}
