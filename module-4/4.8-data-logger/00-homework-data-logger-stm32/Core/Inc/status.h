#ifndef STATUS_H
#define STATUS_H

// What the status line shows; when several hold, the first one in this list wins
typedef enum {
    STATUS_EEPROM_ERROR,  // the settings can't be read
    STATUS_SENSOR_ERROR,  // the BME280 doesn't answer
    STATUS_NO_CREDS,      // no Wi-Fi credentials in the settings yet
    STATUS_INIT,          // waiting for the ESP32 to report
} system_status_t;

#endif
