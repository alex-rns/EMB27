// The user's settings in the 24C32 EEPROM, from address 0: a marker, a CRC, then the settings themselves.
#include <string.h>  // memset
#include "settings.h"
#include "crc8.h"
#include "eeprom.h"

#define SETTINGS_ADDR 0
#define SETTINGS_MAGIC 0xA5          // "saved by this firmware"; change it when settings_t changes
#define POLL_PERIOD_DEFAULT_MS 1000  // the lecture: ~1 s; the credentials have no default

// What lies in the EEPROM
typedef struct {
    uint8_t magic;
    uint8_t crc;  // CRC-8 of settings: a save cut by a power-off doesn't pass
    settings_t settings;
} stored_settings_t;

static void set_defaults(settings_t *s)
{
    memset(s, 0, sizeof *s);  // empty SSID and password
    s->poll_period_ms = POLL_PERIOD_DEFAULT_MS;
}

settings_result_t settings_load(settings_t *s)
{
    stored_settings_t stored;

    if (!eeprom_read(SETTINGS_ADDR, (uint8_t *)&stored, sizeof stored)) {
        set_defaults(s);
        return SETTINGS_EEPROM_ERROR;
    }
    if (stored.magic != SETTINGS_MAGIC
        || stored.crc != crc8((const uint8_t *)&stored.settings, sizeof stored.settings)) {
        set_defaults(s);
        return SETTINGS_EMPTY;
    }
    *s = stored.settings;
    return SETTINGS_OK;
}

bool settings_save(const settings_t *s)
{
    stored_settings_t stored;

    stored.magic = SETTINGS_MAGIC;
    stored.settings = *s;
    // Over the copy, so the CRC covers exactly the bytes that go into the EEPROM
    stored.crc = crc8((const uint8_t *)&stored.settings, sizeof stored.settings);
    return eeprom_write(SETTINGS_ADDR, (const uint8_t *)&stored, sizeof stored);
}
