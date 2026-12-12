#include <stdbool.h>
#include <stdio.h>

#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#define LINK_UART UART_NUM_1   // the link to the STM32; UART0 stays the USB log
#define LINK_TX_GPIO 17        // to the STM32's PA3 (USART2 RX)
#define LINK_RX_GPIO 18        // from the STM32's PA2 (USART2 TX)
#define LINK_BAUD 9600         // the STM32's USART2 is set to 9600 in CubeMX: both sides must match

#define BUTTON_GPIO 0          // the board's BOOT button: shorts GPIO 0 to GND; held during a reset it starts the download mode
#define LED_GPIO 5             // LED + a 220-330 Ohm resistor to GND: HIGH lights it

#define AP_SSID "EMB27-UART-LINK"   // the ESP32's own Wi-Fi network; open, no password: anyone nearby can join
#define AP_MAX_CLIENTS 2            // a phone and a laptop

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

// The ESP32 opens its own Wi-Fi network (soft access point); a client gets an address from it, the ESP32 is 192.168.4.1
static void wifi_ap_init(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());                  // Wi-Fi keeps its calibration data in NVS, a key-value area of the flash
    ESP_ERROR_CHECK(esp_netif_init());                  // the TCP/IP stack
    ESP_ERROR_CHECK(esp_event_loop_create_default());   // Wi-Fi reports its events (a client joined, ...) through it
    esp_netif_create_default_wifi_ap();                 // the access point's network interface, with a DHCP server for the clients

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    wifi_config_t ap = {
        .ap = {
            .ssid = AP_SSID,                  // ssid_len left 0: the name ends at its '\0'
            .authmode = WIFI_AUTH_OPEN,
            .max_connection = AP_MAX_CLIENTS,
        },   // channel left 0: the driver picks one
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap));
    ESP_ERROR_CHECK(esp_wifi_start());
    printf("wifi: network %s is up\n", AP_SSID);
}

// The page at http://192.168.4.1: a click on the button sends POST /toggle and stays on the page.
// The C compiler joins the adjacent string literals into one string; single quotes in the HTML need no escaping in C.
static const char PAGE_HTML[] =
    "<!DOCTYPE html><html lang='en'><head><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<link rel='icon' href='data:,'>"   // an empty icon: the browser asks for no /favicon.ico
    "<title>STM32 LED</title><style>"
    ":root{color-scheme:light dark;--bg:#f2f4f7;--card:#fff;--text:#1d2025;--muted:#6b7280;--accent:#2563eb}"
    "@media(prefers-color-scheme:dark){:root{--bg:#111317;--card:#1b1e24;--text:#e8eaed;--muted:#9aa0a8;--accent:#4f8cff}}"
    "body{margin:0;min-height:100vh;display:grid;place-items:center;background:var(--bg);color:var(--text);"
    "font-family:system-ui,sans-serif}"
    ".card{box-sizing:border-box;width:min(320px,90vw);padding:32px 24px;border-radius:20px;background:var(--card);text-align:center;"
    "box-shadow:0 4px 24px rgba(0,0,0,.12)}"
    "h1{margin:0 0 4px;font-size:22px}"
    "p{margin:0;color:var(--muted);font-size:14px}"
    "button{width:140px;height:140px;margin:28px 0 16px;border:0;border-radius:50%;background:var(--accent);color:#fff;"
    "font-size:20px;font-weight:600;cursor:pointer;transition:transform .1s}"
    "button:active{transform:scale(.94)}"
    "</style></head><body><div class='card'>"
    "<h1>STM32 LED</h1><p>ESP32 &rarr; UART &rarr; STM32</p>"
    "<button onclick='toggle()'>Toggle</button>"
    "<p id='status'>Tap to switch the LED</p>"
    "</div><script>"
    "let sent=0;"
    "function toggle(){"
    "const status=document.getElementById('status');"
    "fetch('/toggle',{method:'POST'})"
    ".then(r=>{if(!r.ok)throw r.status;sent++;status.textContent='Sent: '+sent})"
    ".catch(()=>{status.textContent='No answer from the ESP32'})}"
    "</script></body></html>";

// GET /: sends the page
static esp_err_t page_get(httpd_req_t *req)
{
    printf("web: page sent\n");
    return httpd_resp_sendstr(req, PAGE_HTML);
}

// POST /toggle: sends 'T' to the STM32, like the BOOT button; runs in the server's task, the UART driver locks its TX
static esp_err_t toggle_post(httpd_req_t *req)
{
    uart_write_bytes(LINK_UART, "T", 1);
    printf("web: sent T\n");
    return httpd_resp_send(req, NULL, 0);   // an empty 200 OK: the page has nothing to show
}

static void web_init(void)
{
    httpd_handle_t server = NULL;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();   // port 80
    ESP_ERROR_CHECK(httpd_start(&server, &config));   // the server runs in a FreeRTOS task of its own
    httpd_uri_t page = { .uri = "/", .method = HTTP_GET, .handler = page_get };
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &page));
    httpd_uri_t toggle = { .uri = "/toggle", .method = HTTP_POST, .handler = toggle_post };
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &toggle));
    printf("web: open http://192.168.4.1\n");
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
    wifi_ap_init();
    web_init();

    while (1) {
        handle_button();
        handle_link();
        vTaskDelay(pdMS_TO_TICKS(20));   // 20 ms between reads: longer than the contact bounce, so one press is seen once
    }
}
