#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "encoder.h"

void app_main(void)
{
    encoder_init();

    int last_clicks = 0;
    while (1) {
        int clicks = encoder_clicks();
        if (clicks != last_clicks) {
            printf("clicks %d, %s\n", clicks, clicks > last_clicks ? "clockwise" : "counterclockwise");
            last_clicks = clicks;
        }
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}
