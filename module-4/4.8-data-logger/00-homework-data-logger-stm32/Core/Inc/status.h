#ifndef STATUS_H
#define STATUS_H

// What the status line shows; when several hold, the first one in this list wins
typedef enum {
    STATUS_EEPROM_ERROR,  // the settings can't be read
    STATUS_SENSOR_ERROR,  // the BME280 doesn't answer
    STATUS_NO_CREDS,      // no Wi-Fi credentials in the settings yet
    // The last three come from the ESP32, one at a time: what it reported last
    STATUS_WIFI_ERROR,    // it can't join the network with the stored credentials
    STATUS_INIT,          // it hasn't reported yet
    STATUS_OK,            // it joined the network
} system_status_t;

#endif
