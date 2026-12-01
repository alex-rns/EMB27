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

void app_main(void)
{
    encoder_init();
    button_init();
    servo_init();
    servo_set_angle(LOCK_CLOSED_DEG);
    rgb_led_init();
    safe_start();

    int last_clicks = 0;
    while (1) {
        int clicks = encoder_clicks();
        // One safe_tick per click, so clicks made between two reads aren't lost
        while (last_clicks < clicks) {
            safe_tick(+1);
            last_clicks++;
        }
        while (last_clicks > clicks) {
            safe_tick(-1);
            last_clicks--;
        }
        if (button_pressed()) {
            safe_reset();
        }
        if (safe_take_event() == SAFE_EVENT_OPENED) {
            servo_set_angle(LOCK_OPEN_DEG);
            rgb_led_set(RGB_GREEN);
        }
        // Read often: a click and a click back between two reads cancel out, and the direction change is lost
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
