idf_component_register(
    SRCS "app_main.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES mqtt nvs_flash esp_netif esp_event lwip esp_wifi
    REQUIRES led_strip esp_eth
    PRIV_REQUIRES protocol_examples_common
)
