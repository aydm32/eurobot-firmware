#include "comms.h"
#include "esp_check.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_now.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include <string.h>

static const char *TAG = "comms";
static const uint8_t BCAST[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
static QueueHandle_t s_rxq;

// Runs in the Wi-Fi task: copy and return. Never block here.
static void on_recv(const esp_now_recv_info_t *info, const uint8_t *data,
                    int len) {
  if (len <= 0 || len > COMMS_MAX_LEN)
    return;
  comms_rx_t m;
  memcpy(m.src, info->src_addr, 6);
  m.len = (uint8_t)len;
  memcpy(m.data, data, len);
  xQueueSend(s_rxq, &m, 0); // if the queue is full, the packet is dropped
}

static esp_err_t add_peer(const uint8_t *mac) {
  esp_now_peer_info_t p = {
      .channel = 0, .ifidx = WIFI_IF_STA, .encrypt = false};
  memcpy(p.peer_addr, mac, 6);
  esp_err_t e = esp_now_add_peer(&p);
  return (e == ESP_ERR_ESPNOW_EXIST) ? ESP_OK : e;
}

esp_err_t comms_init(uint8_t channel) {
  s_rxq = xQueueCreate(16, sizeof(comms_rx_t));
  ESP_RETURN_ON_FALSE(s_rxq, ESP_ERR_NO_MEM, TAG, "queue");

  ESP_RETURN_ON_ERROR(esp_netif_init(), TAG, "netif");
  esp_err_t e = esp_event_loop_create_default();
  if (e != ESP_OK && e != ESP_ERR_INVALID_STATE)
    return e;

  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  ESP_RETURN_ON_ERROR(esp_wifi_init(&cfg), TAG, "wifi init");
  ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), TAG, "storage");
  ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "mode");
  ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "start");
  ESP_RETURN_ON_ERROR(esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE), TAG,
                      "channel");

  ESP_RETURN_ON_ERROR(esp_now_init(), TAG, "now init");
  ESP_RETURN_ON_ERROR(esp_now_register_recv_cb(on_recv), TAG, "rx cb");
  return add_peer(BCAST);
}

esp_err_t comms_send(const uint8_t *mac, const void *data, size_t len) {
  const uint8_t *dst = mac ? mac : BCAST;
  if (len == 0 || len > COMMS_MAX_LEN)
    return ESP_ERR_INVALID_SIZE;
  if (!esp_now_is_peer_exist(dst)) {
    esp_err_t e = add_peer(dst);
    if (e != ESP_OK)
      return e;
  }
  return esp_now_send(dst, data, len);
}

bool comms_recv(comms_rx_t *msg, uint32_t timeout_ms) {
  return xQueueReceive(s_rxq, msg, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}
