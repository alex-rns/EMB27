#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "button.h"
#include "encoder.h"
#include "safe.h"

void app_main(void)
{
    encoder_init();
    button_init();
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
        // Read often: a click and a click back between two reads cancel out, and the direction change is lost
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
