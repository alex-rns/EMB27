// The 24C32 EEPROM on the Tiny RTC module (Atmel AT24C32, datasheet doc0336): keeps bytes without power.
#include "eeprom.h"

#define EEPROM_ADDR (0x50 << 1)  // 1010 + A2 A1 A0 = 000 (p. 3); HAL wants it shifted
#define PAGE_SIZE 32             // one write stays inside a page: past its end the address wraps to its start (p. 9)
#define WRITE_CYCLE_MS 10        // tWR max at 2.7-5 V (p. 5): the chip doesn't answer until the write is done
#define I2C_TIMEOUT_MS 100       // far above any transfer: a byte takes ~0.09 ms at 100 kHz

static I2C_HandleTypeDef *s_i2c;

void eeprom_init(I2C_HandleTypeDef *hi2c)
{
    s_i2c = hi2c;
}

bool eeprom_read(uint16_t addr, uint8_t *data, uint16_t len)
{
    // Any length in one transfer: the chip moves to the next address by itself
    return HAL_I2C_Mem_Read(s_i2c, EEPROM_ADDR, addr, I2C_MEMADD_SIZE_16BIT, data, len, I2C_TIMEOUT_MS) == HAL_OK;
}

bool eeprom_write(uint16_t addr, const uint8_t *data, uint16_t len)
{
    while (len > 0) {
        uint16_t chunk = PAGE_SIZE - addr % PAGE_SIZE;  // room left in this page
        if (chunk > len) {
            chunk = len;
        }
        // HAL takes a non-const buffer but only reads it
        if (HAL_I2C_Mem_Write(s_i2c, EEPROM_ADDR, addr, I2C_MEMADD_SIZE_16BIT, (uint8_t *)data, chunk,
                              I2C_TIMEOUT_MS) != HAL_OK) {
            return false;
        }
        HAL_Delay(WRITE_CYCLE_MS);  // the chip is busy writing the page
        addr += chunk;
        data += chunk;
        len -= chunk;
    }
    return true;
}
