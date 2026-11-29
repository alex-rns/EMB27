#include <stdio.h>
#include "driver/pulse_cnt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define ENC_A_GPIO 4   // KY-040 CLK
#define ENC_B_GPIO 5   // KY-040 DT
#define COUNTS_PER_CLICK 4   // X4: one click is one full A/B cycle, 4 edges

void app_main(void)
{
    // The full 16-bit range: the count resets to 0 only at -32768 or 32767
    pcnt_unit_config_t unit_config = {
        .low_limit = -32768,
        .high_limit = 32767,
    };
    pcnt_unit_handle_t unit = NULL;
    ESP_ERROR_CHECK(pcnt_new_unit(&unit_config, &unit));   // a new unit is stopped, at 0

    // Ignore pulses shorter than 10 us (contact bounce); real edges come 2 ms or more apart.
    // The hardware allows at most 1023 APB cycles, about 12.8 us
    pcnt_glitch_filter_config_t filter_config = {
        .max_glitch_ns = 10000,
    };
    ESP_ERROR_CHECK(pcnt_unit_set_glitch_filter(unit, &filter_config));

    // Channel A: counts on both edges of A, B's level picks the direction
    pcnt_chan_config_t chan_a_config = {
        .edge_gpio_num = ENC_A_GPIO,
        .level_gpio_num = ENC_B_GPIO,
    };
    pcnt_channel_handle_t chan_a = NULL;
    ESP_ERROR_CHECK(pcnt_new_channel(unit, &chan_a_config, &chan_a));
    // While B is high: A rising -1, A falling +1
    ESP_ERROR_CHECK(pcnt_channel_set_edge_action(chan_a, PCNT_CHANNEL_EDGE_ACTION_DECREASE,
                                                 PCNT_CHANNEL_EDGE_ACTION_INCREASE));
    // B high: keep that, B low: the opposite
    ESP_ERROR_CHECK(pcnt_channel_set_level_action(chan_a, PCNT_CHANNEL_LEVEL_ACTION_KEEP,
                                                  PCNT_CHANNEL_LEVEL_ACTION_INVERSE));

    // Channel B: the roles swapped (B's edges, A's level), so all 4 edges count (X4)
    pcnt_chan_config_t chan_b_config = {
        .edge_gpio_num = ENC_B_GPIO,
        .level_gpio_num = ENC_A_GPIO,
    };
    pcnt_channel_handle_t chan_b = NULL;
    ESP_ERROR_CHECK(pcnt_new_channel(unit, &chan_b_config, &chan_b));
    // While A is high: B rising +1, B falling -1
    ESP_ERROR_CHECK(pcnt_channel_set_edge_action(chan_b, PCNT_CHANNEL_EDGE_ACTION_INCREASE,
                                                 PCNT_CHANNEL_EDGE_ACTION_DECREASE));
    // A high: keep that, A low: the opposite
    ESP_ERROR_CHECK(pcnt_channel_set_level_action(chan_b, PCNT_CHANNEL_LEVEL_ACTION_KEEP,
                                                  PCNT_CHANNEL_LEVEL_ACTION_INVERSE));

    ESP_ERROR_CHECK(pcnt_unit_enable(unit));
    ESP_ERROR_CHECK(pcnt_unit_start(unit));

    int count = 0;
    int last_clicks = 0;
    while (1) {
        ESP_ERROR_CHECK(pcnt_unit_get_count(unit, &count));
        int clicks = count / COUNTS_PER_CLICK;   // a part-way click (1..3 counts) is dropped
        if (clicks != last_clicks) {
            printf("clicks %d, %s\n", clicks, clicks > last_clicks ? "clockwise" : "counterclockwise");
            last_clicks = clicks;
        }
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}
