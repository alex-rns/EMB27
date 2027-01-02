// Frames of the UART contract (protocol.h). The same file in both projects: change both together.
#include <string.h>  // memcpy
#include "protocol.h"
#include "crc8.h"

// The size of DATA for a message type, or -1 for an unknown type
static int data_size(uint8_t req)
{
    switch (req) {
    case PROTO_MSG_TELEMETRY:
        return sizeof(proto_telemetry_t);
    case PROTO_MSG_SETTINGS_GET:
        return 0;
    case PROTO_MSG_SETTINGS:
    case PROTO_MSG_SETTINGS_SAVE:
        return sizeof(proto_settings_t);
    case PROTO_MSG_STATUS:
        return sizeof(proto_status_t);
    default:
        return -1;
    }
}

size_t proto_frame_build(uint8_t *out, uint8_t req, const void *data, size_t data_len)
{
    out[0] = req;
    if (data_len > 0) {
        memcpy(&out[1], data, data_len);
    }
    out[1 + data_len] = crc8(out, 1 + data_len);  // over REQ and DATA
    return data_len + 2;
}

bool proto_frame_valid(const uint8_t *frame, size_t len)
{
    if (len < 2) {
        return false;
    }
    int size = data_size(frame[0]);
    return size >= 0 && len == (size_t)size + 2 && frame[len - 1] == crc8(frame, len - 1);
}
