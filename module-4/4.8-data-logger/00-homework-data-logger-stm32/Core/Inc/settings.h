#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>
#include <stdint.h>

#define SETTINGS_SSID_MAX 32      // Wi-Fi limits: an SSID has up to 32 bytes,
#define SETTINGS_PASSWORD_MAX 64  // a WPA2 password up to 64 characters

// The user's settings: set on the ESP32's page, kept in the EEPROM
typedef struct {
    uint32_t poll_period_ms;
    char wifi_ssid[SETTINGS_SSID_MAX + 1];  // + '\0'; empty: no credentials yet
    char wifi_password[SETTINGS_PASSWORD_MAX + 1];
} settings_t;

typedef enum {
    SETTINGS_OK,            // read from the EEPROM
    SETTINGS_EMPTY,         // nothing valid there (never saved, or a save cut half-way): the defaults
    SETTINGS_EEPROM_ERROR,  // the EEPROM didn't answer: the defaults
} settings_result_t;

settings_result_t settings_load(settings_t *s);  // *s is always usable afterwards
bool settings_save(const settings_t *s);         // false: the EEPROM didn't answer

#endif
