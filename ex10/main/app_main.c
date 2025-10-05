#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include "esp_wifi.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "protocol_examples_common.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "freertos/queue.h"
#include "lwip/sockets.h"
#include "lwip/dns.h"
#include "lwip/netdb.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include "led_strip.h"
#include "driver/rmt_tx.h"
#include "driver/rmt_rx.h"
#include "driver/gpio.h"

static const char *TAG = "MQTT_LED_STRIP";

#define LED_PIN 48
#define NUM_LEDS 1
#define LED_EXT_PIN 5  // LED ngoài nối vào GPIO2

static led_strip_handle_t led_strip;
    static TaskHandle_t blink_task_handle = NULL;
static bool blink_enabled = false;
static int blink_delay_ms = 500;

// Màu hiện tại
static uint8_t current_r = 255;
static uint8_t current_g = 255;
static uint8_t current_b = 255;
static uint8_t brightness = 255; // 0–255


// Khởi tạo LED ngoài
static void init_ext_led() {
    gpio_config_t io_conf = {
        .pin_bit_mask = 1ULL << LED_EXT_PIN,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = 0,
        .pull_down_en = 0,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);
    gpio_set_level(LED_EXT_PIN, 0); // mặc định tắt
}
// Set LED vật lý
static void set_color_rgb(uint8_t r, uint8_t g, uint8_t b) {
    uint8_t r_adj = (r * brightness) / 255;
    uint8_t g_adj = (g * brightness) / 255;
    uint8_t b_adj = (b * brightness) / 255;

    if (led_strip) {
        led_strip_set_pixel(led_strip, 0, r_adj, g_adj, b_adj);
        led_strip_refresh(led_strip);
    }
}
// Cập nhật màu LED
static void set_led_color(uint8_t r, uint8_t g, uint8_t b) {
    current_r = r;
    current_g = g;
    current_b = b;
    if (!blink_enabled) {
        set_color_rgb(r, g, b);
    }
}

// Task nháy LED
static void blink_task(void *param) {
    while (1) {
        if (blink_enabled) {
            set_color_rgb(current_r, current_g, current_b);
            vTaskDelay(pdMS_TO_TICKS(blink_delay_ms));
            set_color_rgb(0, 0, 0);
            vTaskDelay(pdMS_TO_TICKS(blink_delay_ms));
        } else {
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
}


// Xử lý MQTT
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data) {
    esp_mqtt_event_handle_t event = event_data;
    esp_mqtt_client_handle_t client = event->client;

    switch ((esp_mqtt_event_id_t)event_id) {
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
            esp_mqtt_client_subscribe(client, "/topic/color", 0);
            break;

        case MQTT_EVENT_DATA: {
            ESP_LOGI(TAG, "MQTT_EVENT_DATA");
            char data[64];
            memset(data, 0, sizeof(data));
            memcpy(data, event->data, event->data_len);

            // Nếu SPEED
            if (strncmp(data, "SPEED:", 6) == 0) {
                int val = atoi(data + 6);
                if (val >= 50) {
                    blink_delay_ms = val;
                    ESP_LOGI(TAG, "Set blink speed = %d ms", blink_delay_ms);
                }
            }
            // Nếu lệnh brightness
            else if (strncmp(data, "BRIGHT:", 7) == 0) {
                int val = atoi(data + 7);
                if (val >= 0 && val <= 255) {
                    brightness = val;
                    set_color_rgb(current_r, current_g, current_b);
                    ESP_LOGI(TAG, "Set brightness = %d", brightness);
                }
            }
            // Nếu nháy ON/OFF
            else if (strlen(data) == 1) {
                char val = data[0];
                switch(val) {
                    case '0': // LED đỏ
                        blink_enabled = false;
                        set_color_rgb(255, 0, 0);
                        ESP_LOGI(TAG, "LED RED");
                        break;
                    case '1': // LED xanh lá
                        blink_enabled = false;
                        set_color_rgb(0, 255, 0);
                        ESP_LOGI(TAG, "LED GREEN");
                        break;
                    case '2': // LED xanh dương
                        blink_enabled = false;
                        set_color_rgb(0, 0, 255);
                        ESP_LOGI(TAG, "LED BLUE");
                        break;
                    case '3': // bật nháy
                        blink_enabled = true;
                        ESP_LOGI(TAG, "Blink ON");
                        break;
                    case '4': // tắt nháy, giữ màu
                        blink_enabled = false;
                        set_color_rgb(current_r, current_g, current_b);
                        ESP_LOGI(TAG, "Blink OFF");
                        break;
                    case 'x': // tắt LED
                        blink_enabled = false;
                        current_r = current_g = current_b = 0;
                        set_color_rgb(0,0,0);
                        ESP_LOGI(TAG, "LED OFF");
                        break;
                    case '5': // bật LED ngoài
                        gpio_set_level(LED_EXT_PIN, 1);
                        ESP_LOGI(TAG, "External LED ON");
                        break;
                    case '6': // tắt LED ngoài
                        gpio_set_level(LED_EXT_PIN, 0);
                        ESP_LOGI(TAG, "External LED OFF");
                        break;
                    default:
                        break;
                }
            }
            // Nếu chuỗi màu R,G,B
            else {
                int r, g, b;
                if (sscanf(data, "%d,%d,%d", &r, &g, &b) == 3) {
                    set_led_color(r, g, b);
                    ESP_LOGI(TAG, "Set color RGB=%d,%d,%d", r,g,b);
                }
            }

            break;
        }

        default:
            break;
    }
}

static void mqtt_app_start(void) {
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = CONFIG_BROKER_URL,
    };
    esp_mqtt_client_handle_t client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(client);
}

void app_main(void) {
    ESP_LOGI(TAG, "[APP] Startup..");
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(example_connect());

    // 🔹 Khởi tạo LED ngoài
    init_ext_led();

    // 🔹 Khởi tạo LED Strip
    led_strip_config_t strip_config = {
        .strip_gpio_num = LED_PIN,
        .max_leds = NUM_LEDS,
    };
    led_strip_rmt_config_t rmt_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 10 * 1000 * 1000,
        .mem_block_symbols = 64,
    };
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip));
    ESP_ERROR_CHECK(led_strip_clear(led_strip));
    ESP_ERROR_CHECK(led_strip_refresh(led_strip));

    // 🔹 Task nháy LED
    xTaskCreate(blink_task, "blink_task", 2048, NULL, 5, &blink_task_handle);

    // 🔹 MQTT
    mqtt_app_start();
}

