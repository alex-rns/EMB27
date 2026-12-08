#include <stdbool.h>
#include <stdio.h>

#include "driver/gpio.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LINK_UART UART_NUM_1   // the link to the STM32; UART0 stays the USB log
#define LINK_TX_GPIO 17        // to the STM32's PA3 (USART2 RX)
#define LINK_RX_GPIO 18        // from the STM32's PA2 (USART2 TX)
#define LINK_BAUD 9600         // the STM32's USART2 is set to 9600 in CubeMX: both sides must match

#define BUTTON_GPIO 0          // the board's BOOT button: shorts GPIO 0 to GND; held during a reset it starts the download mode
#define LED_GPIO 5             // LED + a 220-330 Ohm resistor to GND: HIGH lights it

static void link_init(void)
{
    // UART1: 9600 baud, 8 data bits, no parity, 1 stop bit (8N1); the fields left out stay 0: no flow control, the default clock
    uart_config_t uart = {
        .baud_rate = LINK_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
    };
    ESP_ERROR_CHECK(uart_param_config(LINK_UART, &uart));
    ESP_ERROR_CHECK(uart_set_pin(LINK_UART, LINK_TX_GPIO, LINK_RX_GPIO, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    // RX buffer 256 bytes (the driver needs more than the 128-byte hardware FIFO); no TX buffer: a write returns once its bytes are in the TX FIFO
    ESP_ERROR_CHECK(uart_driver_install(LINK_UART, 256, 0, 0, NULL, 0));
}

static void button_init(void)
{
    gpio_config_t button = {
        .pin_bit_mask = 1ULL << BUTTON_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&button));
}

static void led_init(void)
{
    gpio_config_t led = {
        .pin_bit_mask = 1ULL << LED_GPIO,
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_ERROR_CHECK(gpio_config(&led));
    ESP_ERROR_CHECK(gpio_set_level(LED_GPIO, 0));   // off, as handle_link() expects at the start
}

// The moment BOOT goes down, sends 'T' to the STM32
static void handle_button(void)
{
    static bool s_was_down = false;   // BOOT held at a reset starts the download mode, so the program never starts with it down
    bool down = gpio_get_level(BUTTON_GPIO) == 0;
    if (down && !s_was_down) {   // only the moment it goes down
        uart_write_bytes(LINK_UART, "T", 1);   // 'T' = toggle: the STM32 switches its LED
        printf("button: sent T\n");
    }
    s_was_down = down;
}

// Takes one byte from the STM32 per call; each 'T' toggles the LED
static void handle_link(void)
{
    static bool s_led_on = false;   // led_init() starts it off
    uint8_t byte;
    // 0 ticks: don't wait when nothing came; the rest waits in the driver's buffer for the next call
    if (uart_read_bytes(LINK_UART, &byte, 1, 0) == 1 && byte == 'T') {   // the STM32's KEY was pressed
        s_led_on = !s_led_on;
        ESP_ERROR_CHECK(gpio_set_level(LED_GPIO, s_led_on));
        printf("link: got T, LED %s\n", s_led_on ? "on" : "off");
    }
}

void app_main(void)
{
    link_init();
    button_init();
    led_init();

    while (1) {
        handle_button();
        handle_link();
        vTaskDelay(pdMS_TO_TICKS(20));   // 20 ms between reads: longer than the contact bounce, so one press is seen once
    }
}
