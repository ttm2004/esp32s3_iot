idf_component_register(
    SRCS "app_main.c"
    PRIV_REQUIRES esp_wifi esp_netif mqtt nvs_flash driver
    INCLUDE_DIRS "."
)
