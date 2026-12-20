#pragma once
#include "esp_err.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define COMMS_MAX_LEN 250 // ESP-NOW payload limit

typedef struct {
  uint8_t src[6];
  uint8_t len;
  uint8_t data[COMMS_MAX_LEN];
} comms_rx_t;

esp_err_t comms_init(uint8_t channel);
// mac == NULL means broadcast
esp_err_t comms_send(const uint8_t *mac, const void *data, size_t len);
bool comms_recv(comms_rx_t *msg, uint32_t timeout_ms);
