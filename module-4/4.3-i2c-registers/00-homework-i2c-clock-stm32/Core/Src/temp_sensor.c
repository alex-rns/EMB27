// Temperature from the BME280 on the shared I2C bus, through Bosch's BME280_SensorAPI (Core/Src/bme280).
// The library knows the registers and the formulas; this file gives it the bus and picks the settings.
#include <math.h>   // lround
#include "temp_sensor.h"
#include "bme280/bme280.h"

#define SENSOR_ADDR (BME280_I2C_ADDR_PRIM << 1)   // 0x76: SDO tied to GND on the module; HAL wants it shifted
#define I2C_TIMEOUT_MS 10   // the longest transfer (26 bytes of calibration) takes ~3 ms at 100 kHz
#define US_PER_MS 1000u
#define BUS_ERROR (-1)      // any non-zero result tells the library the transfer failed

static struct {
  struct bme280_dev dev;   // the library's state: our bus functions and the chip's calibration
  bool ready;              // init went through: the chip answered with its id and measures
} s_sensor;

// The library's bus functions: it names the register, HAL does the transfer; intf_ptr is our I2C handle
static BME280_INTF_RET_TYPE bus_read(uint8_t reg, uint8_t *data, uint32_t len, void *intf_ptr)
{
  HAL_StatusTypeDef st = HAL_I2C_Mem_Read((I2C_HandleTypeDef *)intf_ptr, SENSOR_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
                                          data, (uint16_t)len, I2C_TIMEOUT_MS);
  return (st == HAL_OK) ? BME280_INTF_RET_SUCCESS : BUS_ERROR;
}

static BME280_INTF_RET_TYPE bus_write(uint8_t reg, const uint8_t *data, uint32_t len, void *intf_ptr)
{
  // HAL takes a non-const buffer but only reads it
  HAL_StatusTypeDef st = HAL_I2C_Mem_Write((I2C_HandleTypeDef *)intf_ptr, SENSOR_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
                                           (uint8_t *)data, (uint16_t)len, I2C_TIMEOUT_MS);
  return (st == HAL_OK) ? BME280_INTF_RET_SUCCESS : BUS_ERROR;
}

static void delay_us(uint32_t period_us, void *intf_ptr)
{
  (void)intf_ptr;
  HAL_Delay((period_us + US_PER_MS - 1) / US_PER_MS);   // HAL counts whole ms: round up, never shorter than asked
}

void temp_sensor_init(I2C_HandleTypeDef *hi2c)
{
  struct bme280_settings settings = {
    .osr_t = BME280_OVERSAMPLING_1X,
    .osr_p = BME280_NO_OVERSAMPLING,   // pressure and humidity are not shown: not measured
    .osr_h = BME280_NO_OVERSAMPLING,
    .filter = BME280_FILTER_COEFF_OFF,
    .standby_time = BME280_STANDBY_TIME_0_5_MS,
  };
  uint32_t meas_us = 0;

  s_sensor.dev.intf = BME280_I2C_INTF;
  s_sensor.dev.intf_ptr = hi2c;
  s_sensor.dev.read = bus_read;
  s_sensor.dev.write = bus_write;
  s_sensor.dev.delay_us = delay_us;

  // init checks the chip id (0x60), resets the chip and reads its calibration; normal mode measures on its own
  s_sensor.ready = bme280_init(&s_sensor.dev) == BME280_OK
                && bme280_set_sensor_settings(BME280_SEL_ALL_SETTINGS, &settings, &s_sensor.dev) == BME280_OK
                && bme280_set_sensor_mode(BME280_POWERMODE_NORMAL, &s_sensor.dev) == BME280_OK
                && bme280_cal_meas_delay(&meas_us, &settings) == BME280_OK;
  delay_us(meas_us, NULL);   // the first measurement: before it the registers hold their reset value
}

bool temp_sensor_read(int16_t *tenths_c)
{
  struct bme280_data data;

  if (!s_sensor.ready || bme280_get_sensor_data(BME280_TEMP, &data, &s_sensor.dev) != BME280_OK) {
    return false;
  }
  *tenths_c = (int16_t)lround(data.temperature * 10.0);   // the library's default build gives degC as a double
  return true;
}
