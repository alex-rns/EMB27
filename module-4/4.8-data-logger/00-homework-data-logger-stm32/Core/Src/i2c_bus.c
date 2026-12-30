// A reset (NRST, a flash) can stop SCL in the middle of a byte a device is sending. The device keeps waiting for
// the rest of its clocks and holds SDA low, so the bus stays busy until its power goes. The I2C specification's
// bus clear (UM10204 rev. 7, 3.1.16): send nine clock pulses, the device lets SDA go within them.
#include "i2c_bus.h"

#define SCL_PIN GPIO_PIN_6  // PB6 = I2C1 SCL (the .ioc)
#define SDA_PIN GPIO_PIN_7  // PB7 = I2C1 SDA
#define CLOCK_PULSES 9
#define HALF_PERIOD_MS 1    // a slow clock is fine: I2C has no lowest clock frequency (UM10204 table 10: fSCL min 0)

void i2c_bus_clear(I2C_HandleTypeDef *hi2c)
{
    HAL_I2C_DeInit(hi2c);  // PB6/PB7 stop being I2C1's pins

    // Open drain like I2C: 1 lets the pull-ups lift the line, 0 pulls it low; SDA is only read
    HAL_GPIO_WritePin(GPIOB, SCL_PIN | SDA_PIN, GPIO_PIN_SET);
    GPIO_InitTypeDef pins = {
        .Pin = SCL_PIN | SDA_PIN, .Mode = GPIO_MODE_OUTPUT_OD, .Pull = GPIO_NOPULL, .Speed = GPIO_SPEED_FREQ_LOW,
    };
    HAL_GPIO_Init(GPIOB, &pins);

    for (int i = 0; i < CLOCK_PULSES && HAL_GPIO_ReadPin(GPIOB, SDA_PIN) == GPIO_PIN_RESET; i++) {
        HAL_GPIO_WritePin(GPIOB, SCL_PIN, GPIO_PIN_RESET);
        HAL_Delay(HALF_PERIOD_MS);
        HAL_GPIO_WritePin(GPIOB, SCL_PIN, GPIO_PIN_SET);
        HAL_Delay(HALF_PERIOD_MS);
    }
    // No STOP of our own: I2C1's next START resets every device's transfer anyway, and a STOP is what makes the
    // EEPROM write the bytes it has (doc0336 p. 9), so after a reset in a write it would store a cut page

    HAL_I2C_Init(hi2c);  // I2C1 again: HAL_I2C_MspInit gives PB6/PB7 back to it
}
