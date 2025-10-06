#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "mqtt_client.h"
#include "driver/gpio.h"
#include "esp_netif.h"

// ====== WiFi & MQTT config ======
#define WIFI_SSID "_tm_"
#define WIFI_PASS "18191011"
#define MQTT_BROKER_URI "mqtt://192.168.181.248:1883"

// Tách riêng 2 topic
#define MQTT_TOPIC_CONTROL "/device/esp32s3/led/control"
#define MQTT_TOPIC_STATUS  "/device/esp32s3/led/status"

// ====== LED GPIO ======
#define LED_GPIO GPIO_NUM_5

static const char *TAG = "ESP32S3_LED";
static esp_mqtt_client_handle_t mqtt_client = NULL;

// ====== Publish trạng thái LED ======
static void publish_led_status(const char *status) {
    if (mqtt_client == NULL) return;
    esp_mqtt_client_publish(mqtt_client, MQTT_TOPIC_STATUS, status, 0, 0, 0);
    ESP_LOGI(TAG, "Published status: %s", status);
}

// ====== MQTT Event Handler ======
static void mqtt_event_handler(void *handler_args, esp_event_base_t base,
                               int32_t event_id, void *event_data) {
    esp_mqtt_event_handle_t event = event_data;
    switch ((esp_mqtt_event_id_t)event_id) {
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG, "MQTT Connected");
            // Sub vào control topic để nhận lệnh
            esp_mqtt_client_subscribe(mqtt_client, MQTT_TOPIC_CONTROL, 0);
            break;

        case MQTT_EVENT_DATA: {
            char msg[32];
            snprintf(msg, event->data_len + 1, "%.*s", event->data_len, event->data);
            ESP_LOGI(TAG, "Received on %.*s: %s", event->topic_len, event->topic, msg);

            if (strcmp(msg, "ON") == 0) {
                gpio_set_level(LED_GPIO, 1);
                ESP_LOGI(TAG, "LED ON");
                publish_led_status("ON");   // báo ngược về backend
            } else if (strcmp(msg, "OFF") == 0) {
                gpio_set_level(LED_GPIO, 0);
                ESP_LOGI(TAG, "LED OFF");
                publish_led_status("OFF");  // báo ngược về backend
            }
            break;
        }
        default:
            break;
    }
}

// ====== WiFi Init ======
static void wifi_init(void) {
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
        },
    };

    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    esp_wifi_start();
    esp_wifi_set_ps(WIFI_PS_NONE);
    esp_wifi_connect();
}

// ====== Main ======
void app_main(void) {
    nvs_flash_init();

    gpio_reset_pin(LED_GPIO);
    gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);

    wifi_init();

    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_BROKER_URI,
    };

    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(mqtt_client);
}
