#ifndef WIFI_H
#define WIFI_H

typedef enum {
    WIFI_STATE_IDLE,  // no credentials tried yet
    WIFI_STATE_CONNECTING,
    WIFI_STATE_CONNECTED,  // joined and got an IP address
    WIFI_STATE_FAILED,     // the attempt failed, or the connection dropped later
} wifi_state_t;

// Item 7: starts the ESP32's own network (AP, always on, for the settings page) and the station side (STA), idle
void wifi_init(void);
// Item 9: one attempt to join the home network with these credentials; the result shows in wifi_state()
void wifi_connect(const char *ssid, const char *password);
wifi_state_t wifi_state(void);

#endif
