idf_component_register(
    SRCS "sensor.h" "DHT22.c" "app_main.c"
    PRIV_REQUIRES esp_wifi nvs_flash esp_netif mqtt driver log
    INCLUDE_DIRS "."
)
