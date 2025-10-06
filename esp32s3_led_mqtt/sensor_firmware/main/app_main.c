#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "DHT22.h"
#include "mqtt_client.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_netif.h"

// ====== WiFi & MQTT config ======
#define WIFI_SSID "Niem Toan"
#define WIFI_PASS "0387254395phamvannam"
#define MQTT_BROKER_URI "mqtt://192.168.1.7:1883"

#define MQTT_TOPIC_TEMP    "/device/esp32s3/temperature/status"
#define MQTT_TOPIC_STATUS  "/device/esp32s3/led/status"
#define MQTT_TOPIC_THRESH  "/device/esp32s3/temperature/control"

// ====== GPIO ======
#define LED_GPIO 5
#define DHT_GPIO 4

static const char *TAG = "SENSOR";
static esp_mqtt_client_handle_t mqtt_client = NULL;

static float threshold = 40.0;   // Ngưỡng mặc định (°C)

// ====== Publish helper ======
static void publish_mqtt(const char *topic, const char *msg) {
    if (mqtt_client == NULL) return;
    esp_mqtt_client_publish(mqtt_client, topic, msg, 0, 0, 0);
    ESP_LOGI(TAG, "Published [%s] -> %s", topic, msg);
}

// ====== MQTT Event Handler ======
static void mqtt_event_handler(void *handler_args, esp_event_base_t base,
                               int32_t event_id, void *event_data) {
    esp_mqtt_event_handle_t event = event_data;
    switch ((esp_mqtt_event_id_t)event_id) {
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG, "MQTT Connected");
            esp_mqtt_client_subscribe(mqtt_client, MQTT_TOPIC_THRESH, 0);
            break;

        case MQTT_EVENT_DATA: {
            char msg[32];
            snprintf(msg, event->data_len + 1, "%.*s", event->data_len, event->data);

            if (strncmp(event->topic, MQTT_TOPIC_THRESH, event->topic_len) == 0) {
                threshold = atof(msg);
                ESP_LOGI(TAG, "New threshold updated: %.2f°C", threshold);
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
    esp_wifi_connect();
}

// ====== Task đọc DHT22 ======
static void sensor_task(void *pvParameter) {
    setDHTgpio(DHT_GPIO);

    while (1) {
        int ret = readDHT();
        if (ret == DHT_OK) {
            float t = getTemperature();
            float h = getHumidity();

            ESP_LOGI(TAG, "Temp: %.1f°C | Hum: %.1f%%", t, h);

            char temp_str[16];
            snprintf(temp_str, sizeof(temp_str), "%.1f", t);
            publish_mqtt(MQTT_TOPIC_TEMP, temp_str);

            // Điều khiển LED theo threshold
            if (t > threshold) {
                gpio_set_level(LED_GPIO, 1);
                publish_mqtt(MQTT_TOPIC_STATUS, "ON");
            } else {
                gpio_set_level(LED_GPIO, 0);
                publish_mqtt(MQTT_TOPIC_STATUS, "OFF");
            }
        } else {
            ESP_LOGW(TAG, "DHT22 read error");
        }
        vTaskDelay(5000 / portTICK_PERIOD_MS);
    }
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

    xTaskCreate(&sensor_task, "sensor_task", 4096, NULL, 5, NULL);
}
