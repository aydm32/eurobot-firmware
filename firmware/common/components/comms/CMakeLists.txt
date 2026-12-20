idf_component_register(
    SRCS           "comms.c"
    INCLUDE_DIRS   "include"
    REQUIRES       protocol
    PRIV_REQUIRES  esp_wifi esp_netif esp_event driver
)
