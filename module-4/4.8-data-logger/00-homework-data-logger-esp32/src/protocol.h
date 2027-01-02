// The UART contract between the STM32 and the ESP32. The same file in both projects: change both together.
//
// A frame: [REQ][DATA][CRC]
//   REQ   1 byte, the message type below; it also fixes the size of DATA, so there is no length byte
//   DATA  0 to 102 bytes: the message's struct, byte for byte
//   CRC   1 byte, CRC-8 (crc8.h) over REQ and DATA
// UART 115200 baud, 8N1. A frame goes out in one piece; the receiver takes the bytes up to a pause as one frame and
// drops it when its length or its CRC is wrong.
//
// DATA is the struct's bytes as they lie in memory. That works because both chips are little-endian (a number's low
// byte comes first) and "packed" stops the compiler from putting padding bytes between the fields.
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    PROTO_MSG_TELEMETRY = 0x01,      // STM32 -> ESP32, every poll period: proto_telemetry_t
    PROTO_MSG_SETTINGS_GET = 0x02,   // ESP32 -> STM32, no DATA
    PROTO_MSG_SETTINGS = 0x03,       // STM32 -> ESP32, the answer: proto_settings_t (an empty SSID: no credentials)
    PROTO_MSG_SETTINGS_SAVE = 0x04,  // ESP32 -> STM32: proto_settings_t; the answer is a STATUS
    PROTO_MSG_STATUS = 0x05,         // both ways: proto_status_t
} proto_msg_t;

typedef struct __attribute__((packed)) {
    uint16_t year;  // the RTC time of the reading
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    int16_t temp_tenths;  // tenths of a degree C: 235 is 23.5 C
    uint8_t humidity_pct;
    uint16_t pressure_hpa;
} proto_telemetry_t;

typedef struct __attribute__((packed)) {
    uint32_t poll_period_ms;
    char wifi_ssid[33];      // up to 32 bytes + '\0', the rest zeros
    char wifi_password[65];  // up to 64 characters + '\0'
} proto_settings_t;

// The poll periods SETTINGS_SAVE accepts. Faster than 200 ms the STM32 can't keep the period: drawing and sending a
// screen frame holds its loop up to ~140 ms every 200 ms. Slower than an hour a logger looks broken
#define PROTO_POLL_MIN_MS 200
#define PROTO_POLL_MAX_MS 3600000

typedef enum {
    PROTO_CODE_OK = 0,             // from the ESP32: Wi-Fi joined, ready; from the STM32: the settings are saved
    PROTO_CODE_WIFI_FAILED = 1,    // the stored credentials don't work
    PROTO_CODE_SENSOR_FAILED = 2,  // the BME280 doesn't answer
    PROTO_CODE_EEPROM_FAILED = 3,  // the EEPROM doesn't answer
    PROTO_CODE_BAD_SETTINGS = 4,   // SETTINGS_SAVE with a poll period out of PROTO_POLL_MIN_MS..PROTO_POLL_MAX_MS
} proto_code_t;

typedef struct __attribute__((packed)) {
    uint8_t code;  // proto_code_t
} proto_status_t;

// The sizes both sides count on: a mismatch fails the build here, not on the wire
_Static_assert(sizeof(proto_telemetry_t) == 12, "telemetry DATA is 12 bytes");
_Static_assert(sizeof(proto_settings_t) == 102, "settings DATA is 102 bytes");
_Static_assert(sizeof(proto_status_t) == 1, "status DATA is 1 byte");

#define PROTO_FRAME_MAX (1 + sizeof(proto_settings_t) + 1)  // the longest frame, 104 bytes

// Writes [req][data][crc] into out (PROTO_FRAME_MAX bytes) and returns the frame's length
size_t proto_frame_build(uint8_t *out, uint8_t req, const void *data, size_t data_len);
// true when the bytes are one whole frame: a known type, the length that type has, the right CRC
bool proto_frame_valid(const uint8_t *frame, size_t len);

#endif
