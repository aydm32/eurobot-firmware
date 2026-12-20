idf_component_register(
    SRC_DIRS      "." "roles"
    INCLUDE_DIRS  "."
    REQUIRES  hal_motor driver comms protocol nvs_flash esp_timer
)

