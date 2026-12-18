idf_component_register(
    SRCS           "comms.c" "sync.c"
    INCLUDE_DIRS   "include"
    REQUIRES       protocol
    PRIV_REQUIRES  esp_wifi esp_netif esp_event nvs_flash esp_timer
)
