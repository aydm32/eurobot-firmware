#include "comms.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "protocol.h"
#include <inttypes.h>
#include <string.h>

#define CHANNEL 1
#define MY_ID 2   // PC = 0; decide the other IDs in parameters.md
#define MY_ROLE 0 // 0 holder, 1 toucher, 2 shooter (later from NVS)
#define LED_GPIO 4

static const char *TAG = "knights";

static uint16_t s_vbat_mv = 0;

/*
static void led_task(void *arg) {

  while (1) {
  }
} */

static void handle_frame(const uint8_t *src_mac, const proto_hdr_t *h,
                         const uint8_t *pl) {
  switch (h->type) {

  case MSG_PING: {
    /* Build PONG status payload — 8 bytes, format:
     *   [role:1][state:1][vbat_mv:2][uptime_ms:4]
     * The PING payload (timestamp) is ignored; PONG carries our own
     * status instead. RTT is not computed on this path. */
    uint32_t up_ms = (uint32_t)(esp_timer_get_time() / 1000);

    uint8_t pong[8];
    pong[0] = MY_ROLE;
    pong[1] = 0;                     // state: 0 = idle
    memcpy(&pong[2], &s_vbat_mv, 2); // little-endian u16
    memcpy(&pong[4], &up_ms, 4);     // little-endian u32

    uint8_t reply[32];
    int n = proto_pack(reply, sizeof reply, MSG_PONG, MY_ID, h->seq, pong,
                       sizeof pong);
    if (n > 0)
      comms_send(src_mac, reply, n); // reply to the sender (dongle)
    ESP_LOGI(TAG, "ping seq=%u", h->seq);
    break;
  }

  case MSG_PONG:
    /* We don't consume PONGs. */
    break;

  case MSG_CMD: {
    if (h->len < 2)
      break;
    uint8_t subsys = pl[0];
    uint8_t cmd = pl[1];
    if (subsys == SUBSYS_LED && cmd == LED_CMD_SET && h->len == 3) {
      gpio_set_level(LED_GPIO, pl[2] ? 1 : 0);
      ESP_LOGI(TAG, "LED=%u", pl[2]);
    }
    break;
  }

  default:
    break;
  }
}

static void rx_task(void *arg) {
  comms_rx_t msg;
  while (1) {

    if (!comms_recv(&msg, 100))
      continue;

    proto_hdr_t h;
    const uint8_t *pl;

    if (proto_unpack(msg.data, msg.len, &h, &pl)) {
      ESP_LOGW(TAG, "bad frame (%u bytes)", msg.len);
      continue;
    }

    handle_frame(msg.src, &h, pl);
  }
}

void app_main(void) {

  gpio_reset_pin(LED_GPIO);
  gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
  gpio_set_level(LED_GPIO, 0);
  ESP_ERROR_CHECK(nvs_flash_init());
  ESP_ERROR_CHECK(comms_init(CHANNEL));
  xTaskCreate(rx_task, "rx", 4096, NULL, 5, NULL);

  while (1)
    vTaskDelay(pdMS_TO_TICKS(1000));
}
