#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "button.h"
#include "encoder.h"
#include "rgb_led.h"
#include "safe.h"
#include "servo.h"

// The servo is the safe's lock
#define LOCK_CLOSED_DEG 0.0f   // the bolt is out
#define LOCK_OPEN_DEG 90.0f    // a quarter turn pulls it back

#define WRONG_ALARM_MS 3000   // how long the LED blinks after a wrong code

// Feeds the safe one tick per encoder click since the last read, so no click is lost
static void handle_encoder(void)
{
    static int s_last_clicks = 0;   // a new PCNT unit starts at 0
    int clicks = encoder_clicks();
    while (s_last_clicks < clicks) {
        safe_tick(+1);
        s_last_clicks++;
    }
    while (s_last_clicks > clicks) {
        safe_tick(-1);
        s_last_clicks--;
    }
}

static void handle_button(void)
{
    if (button_pressed()) {
        safe_reset();
    }
}

// Turns what the safe just did into the lock and the LED
static void handle_safe_event(void)
{
    switch (safe_take_event()) {
    case SAFE_EVENT_OPENED:
        servo_set_angle(LOCK_OPEN_DEG);
        rgb_led_set(RGB_GREEN);
        break;
    case SAFE_EVENT_WRONG:
        rgb_led_alarm(WRONG_ALARM_MS);
        break;
    case SAFE_EVENT_LOCKED:
        rgb_led_alarm_forever();
        break;
    case SAFE_EVENT_NONE:
        break;
    }
}

void app_main(void)
{
    encoder_init();
    button_init();
    servo_init();
    servo_set_angle(LOCK_CLOSED_DEG);
    rgb_led_init();
    safe_start();

    while (1) {
        handle_encoder();
        handle_button();
        handle_safe_event();
        rgb_led_update();
        // Read often: a click and a click back between two reads cancel out, and the direction change is lost
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
