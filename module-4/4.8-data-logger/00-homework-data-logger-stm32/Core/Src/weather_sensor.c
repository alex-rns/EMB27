// Temperature, humidity and pressure from the BME280 through Bosch's BME280_SensorAPI (Core/Src/bme280).
// The library knows the registers and the formulas; this file gives it the bus and the settings.
#include <math.h>  // lround
#include "weather_sensor.h"
#include "bme280/bme280.h"

#define SENSOR_ADDR (BME280_I2C_ADDR_PRIM << 1)  // 0x76: SDO tied to GND on the module; HAL wants it shifted
#define I2C_TIMEOUT_MS 10  // the longest transfer (26 bytes of calibration) takes ~3 ms at 100 kHz
#define FIRST_MEAS_MS 10   // one measurement of all three at x1 takes at most 9.3 ms (datasheet, appendix B)

static struct bme280_dev s_device;  // the library's state: our bus functions and the chip's calibration
static bool s_ready;             // the sensor answered during init

// The library's bus functions: it names the register, HAL does the transfer; intf_ptr is our I2C handle.
// HAL_OK is 0, which is also the library's "success".
static BME280_INTF_RET_TYPE bus_read(uint8_t reg, uint8_t *data, uint32_t len, void *intf_ptr)
{
    return (BME280_INTF_RET_TYPE)HAL_I2C_Mem_Read(intf_ptr, SENSOR_ADDR, reg, I2C_MEMADD_SIZE_8BIT, data,
                                                  (uint16_t)len, I2C_TIMEOUT_MS);
}

static BME280_INTF_RET_TYPE bus_write(uint8_t reg, const uint8_t *data, uint32_t len, void *intf_ptr)
{
    // HAL takes a non-const buffer but only reads it
    return (BME280_INTF_RET_TYPE)HAL_I2C_Mem_Write(intf_ptr, SENSOR_ADDR, reg, I2C_MEMADD_SIZE_8BIT, (uint8_t *)data,
                                                   (uint16_t)len, I2C_TIMEOUT_MS);
}

static void delay_us(uint32_t period_us, void *intf_ptr)
{
    (void)intf_ptr;
    HAL_Delay((period_us + 999) / 1000);  // rounded up to whole ms; HAL_Delay adds a tick, so never shorter
}

void weather_sensor_init(I2C_HandleTypeDef *hi2c)
{
    struct bme280_settings settings = {
        .osr_t = BME280_OVERSAMPLING_1X,  // one sample of each value
        .osr_p = BME280_OVERSAMPLING_1X,
        .osr_h = BME280_OVERSAMPLING_1X,
        .filter = BME280_FILTER_COEFF_OFF,
        .standby_time = BME280_STANDBY_TIME_0_5_MS,
    };

    s_device.intf = BME280_I2C_INTF;
    s_device.intf_ptr = hi2c;
    s_device.read = bus_read;
    s_device.write = bus_write;
    s_device.delay_us = delay_us;

    // && stops at the first call that fails
    s_ready = bme280_init(&s_device) == BME280_OK  // checks the chip id (0x60), resets the chip, reads its calibration
              && bme280_set_sensor_settings(BME280_SEL_ALL_SETTINGS, &settings, &s_device) == BME280_OK
              && bme280_set_sensor_mode(BME280_POWERMODE_NORMAL, &s_device) == BME280_OK;  // measures on its own
    if (s_ready) {
        HAL_Delay(FIRST_MEAS_MS);  // wait for the first result
    }
}

bool weather_sensor_read(weather_t *w)
{
    struct bme280_data data;

    if (!s_ready || bme280_get_sensor_data(BME280_ALL, &data, &s_device) != BME280_OK) {
        return false;
    }
    // The library's default build gives doubles: degC, %RH and Pa
    w->temp_tenths = (int16_t)lround(data.temperature * 10);
    w->humidity_pct = (uint8_t)lround(data.humidity);
    w->pressure_hpa = (uint16_t)lround(data.pressure / 100);
    return true;
}
