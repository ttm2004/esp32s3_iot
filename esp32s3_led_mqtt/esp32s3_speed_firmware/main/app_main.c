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
#include "driver/ledc.h"
#include "esp_netif.h"

// ====== WiFi & MQTT config ======
#define WIFI_SSID "Niem Toan"
#define WIFI_PASS "0387254395phamvannam"
#define MQTT_BROKER_URI "mqtt://192.168.1.29:1883"

// MQTT topics
#define MQTT_TOPIC_CONTROL "/device/esp32s3/motor/control"
#define MQTT_TOPIC_STATUS  "/device/esp32s3/motor/status"

// ====== Motor Pins (L298N) ======
#define IN1_GPIO GPIO_NUM_6
#define IN2_GPIO GPIO_NUM_7
#define ENA_GPIO GPIO_NUM_9   // PWM speed

static const char *TAG = "ESP32S3_MOTOR";
static esp_mqtt_client_handle_t mqtt_client = NULL;

// ====== PWM Config ======
#define LEDC_CHANNEL   LEDC_CHANNEL_0
#define LEDC_TIMER     LEDC_TIMER_0
#define LEDC_MODE      LEDC_LOW_SPEED_MODE

#define LEDC_DUTY_RES  LEDC_TIMER_10_BIT // 10-bit resolution (0-1023)
#define LEDC_FREQUENCY 5000              // 5 KHz PWM

// ====== Publish trạng thái ======
static void publish_motor_status(const char *status) {
    if (mqtt_client == NULL) return;
    esp_mqtt_client_publish(mqtt_client, MQTT_TOPIC_STATUS, status, 0, 0, 0);
    ESP_LOGI(TAG, "Published status: %s", status);
}

// ====== Set motor speed ======
static void motor_set_speed(int percent) {
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    int duty = (percent * 1023) / 100; // chuyển % sang duty 0-1023
    ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, duty);
    ledc_update_duty(LEDC_MODE, LEDC_CHANNEL);
    ESP_LOGI(TAG, "Motor speed set: %d%%", percent);
    char buf[32];
    snprintf(buf, sizeof(buf), "SPEED:%d", percent);
    publish_motor_status(buf);
}

// ====== Motor ON/OFF ======
static void motor_control(const char *cmd) {
    if (strcmp(cmd, "ON") == 0) {
        gpio_set_level(IN1_GPIO, 1);
        gpio_set_level(IN2_GPIO, 0);  // quay thuận
        motor_set_speed(100); // full speed
        publish_motor_status("ON");
    } else if (strcmp(cmd, "OFF") == 0) {
        motor_set_speed(0);
        gpio_set_level(IN1_GPIO, 0);
        gpio_set_level(IN2_GPIO, 0);
        publish_motor_status("OFF");
    } else if (strncmp(cmd, "SPEED:", 6) == 0) {
        int spd = atoi(cmd + 6);
        motor_set_speed(spd);
    } else {
        ESP_LOGW(TAG, "Unknown command: %s", cmd);
    }
}

// ====== MQTT Event Handler ======
static void mqtt_event_handler(void *handler_args, esp_event_base_t base,
                               int32_t event_id, void *event_data) {
    esp_mqtt_event_handle_t event = event_data;
    switch ((esp_mqtt_event_id_t)event_id) {
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG, "MQTT Connected");
            esp_mqtt_client_subscribe(mqtt_client, MQTT_TOPIC_CONTROL, 0);
            break;

        case MQTT_EVENT_DATA: {
            char msg[64];
            snprintf(msg, event->data_len + 1, "%.*s", event->data_len, event->data);
            ESP_LOGI(TAG, "Received on %.*s: %s", event->topic_len, event->topic, msg);
            motor_control(msg);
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

// ====== Main ======
void app_main(void) {
    nvs_flash_init();

    // Motor pins
    gpio_reset_pin(IN1_GPIO);
    gpio_reset_pin(IN2_GPIO);
    gpio_set_direction(IN1_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_direction(IN2_GPIO, GPIO_MODE_OUTPUT);

    // PWM config for ENA
    ledc_timer_config_t timer_conf = {
        .speed_mode = LEDC_MODE,
        .timer_num = LEDC_TIMER,
        .duty_resolution = LEDC_DUTY_RES,
        .freq_hz = LEDC_FREQUENCY,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ledc_timer_config(&timer_conf);

    ledc_channel_config_t channel_conf = {
        .gpio_num = ENA_GPIO,
        .speed_mode = LEDC_MODE,
        .channel = LEDC_CHANNEL,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER,
        .duty = 0,
        .hpoint = 0,
    };
    ledc_channel_config(&channel_conf);

    wifi_init();

    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_BROKER_URI,
    };

    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(mqtt_client);
}
