#include "comms.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal_motor.h"
#include "nvs_flash.h"
#include "protocol.h"
#include <inttypes.h>
#include <string.h>

#define CHANNEL 1
#define MY_ID 1 // use 2 on the second board (later: from NVS)

static const char *TAG = "knights";
// static volatile uint32_t s_sent;

QueueHandle_t queue = NULL;

typedef struct {
  float u;
  char side;
} cmd_t;

/*
static void ping_task(void *arg) {
  uint16_t seq = 0;
  for (;;) {
    uint32_t t = (uint32_t)esp_timer_get_time();
    uint8_t buf[32];
    int n = proto_pack(buf, sizeof buf, MSG_PING, MY_ID, seq++, &t, sizeof t);
    if (comms_send(NULL, buf, n) == ESP_OK)
      s_sent++;
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}
*/

static void motor_task(void *arg) {
  motor_stop();
  static cmd_t cmd;
  while (1) {
    if (xQueueReceive(queue, &cmd, portMAX_DELAY) == pdPASS) {
      motor_side_t side = (cmd.side == 'R' ? MOTOR_RIGHT : MOTOR_LEFT);
      motor_set(side, cmd.u);
      vTaskDelay(pdMS_TO_TICKS(100));
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

static void cmd_rcv(void *arg) {

  comms_rx_t m;
  while (1) {
    if (comms_recv(&m, 100)) {
      proto_hdr_t h;
      const uint8_t *pl;
      if (proto_unpack(m.data, m.len, &h, &pl) == 0) {
        xQueueSend(queue, m.data, portMAX_DELAY);
      }
    }
  }
  vTaskDelay(pdMS_TO_TICKS(50));
}

void app_main(void) {
  ESP_ERROR_CHECK(nvs_flash_init());
  ESP_ERROR_CHECK(comms_init(CHANNEL));
  motor_cfg_t motor_cfg[MOTOR_COUNT] = {
      [MOTOR_RIGHT] = {.in1 = 4, .in2 = 5, .inverted = 0, .deadband = 0.0},
      [MOTOR_LEFT] = {.in1 = 6, .in2 = 7, .inverted = 0, .deadband = 0.0}};
  ESP_ERROR_CHECK(motor_init(motor_cfg));
  // xTaskCreate(ping_task, "ping", 4096, NULL, 5, NULL);

  queue = xQueueCreate(10, sizeof(cmd_t));
  if (queue == NULL) {
    ESP_LOGE(TAG, "queue failed");
  }

  xTaskCreate(motor_task, "motors", 4096, NULL, 5, NULL);
  xTaskCreate(cmd_rcv, "recieve", 4096, NULL, 5, NULL);
  // uint32_t pongs = 0, bad = 0;
  // uint64_t rtt_sum = 0;
  // int64_t last = esp_timer_get_time();

  for (;;) {

    /* if (comms_recv(&m, 100)) {
      proto_hdr_t h;
      const uint8_t *pl;
      if (proto_unpack(m.data, m.len, &h, &pl) != 0) {
        bad++;
      } else if (h.type == MSG_PING) {
        uint8_t buf[32];
        int n = proto_pack(buf, sizeof buf, MSG_PONG, MY_ID, h.seq, pl, h.len);
        comms_send(m.src, buf, n); // unicast reply to the sender
      } else if (h.type == MSG_PONG && h.len == sizeof(uint32_t)) {
        uint32_t t0;
        memcpy(&t0, pl, sizeof t0);
        rtt_sum += (uint32_t)esp_timer_get_time() - t0;
        pongs++;
      }
    } */

    /*
    if (esp_timer_get_time() - last > 1000000) {
      last += 1000000;
      ESP_LOGI(TAG,
               "sent=%" PRIu32 " pong=%" PRIu32 " bad=%" PRIu32
               " avg_rtt=%" PRIu32 " us",
               s_sent, pongs, bad, pongs ? (uint32_t)(rtt_sum / pongs) : 0);
    }
    */
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}
