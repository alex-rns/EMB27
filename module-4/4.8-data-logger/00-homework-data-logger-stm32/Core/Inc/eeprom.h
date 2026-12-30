#ifndef EEPROM_H
#define EEPROM_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32f4xx_hal.h"  // I2C_HandleTypeDef

#define EEPROM_SIZE 4096  // bytes in the 24C32: addr + len must stay within it

void eeprom_init(I2C_HandleTypeDef *hi2c);
bool eeprom_read(uint16_t addr, uint8_t *data, uint16_t len);         // false: the chip didn't answer
bool eeprom_write(uint16_t addr, const uint8_t *data, uint16_t len);  // blocks ~10 ms per 32-byte page

#endif
