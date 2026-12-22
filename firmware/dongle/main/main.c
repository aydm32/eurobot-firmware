#include "cobs.h"
#include "comms.h"
#include "crc.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include <string.h>

#define CHANNEL 1                       // same as the robots
#define RAW_MAX (6 + COMMS_MAX_LEN + 2) // mac + frame + crc
#define PC_UART UART_NUM_0

static void pc_write(const uint8_t *d, size_t n) {
  uart_write_bytes(PC_UART, d, n);
}

static int pc_read_byte(uint8_t *b) {
  return uart_read_bytes(PC_UART, b, 1, portMAX_DELAY);
}

// radio -> PC
static void send_to_pc(const uint8_t *mac, const uint8_t *data, uint8_t len) {
  uint8_t raw[RAW_MAX];
  memcpy(raw, mac, 6);
  memcpy(raw + 6, data, len);
  uint16_t crc = crc16_ccitt(raw, 6 + len);
  raw[6 + len] = crc & 0xFF;
  raw[7 + len] = crc >> 8;

  uint8_t enc[RAW_MAX + 8];
  size_t n = cobs_encode(raw, 8 + len, enc);
  enc[n++] = 0x00;
  pc_write(enc, n);
}

// PC -> radio
static void pc_rx_task(void *arg) {
  uint8_t buf[RAW_MAX + 8], raw[RAW_MAX + 8];
  size_t idx = 0;
  for (;;) {
    uint8_t b;
    if (pc_read_byte(&b) != 1)
      continue;
    if (b != 0) {
      if (idx < sizeof buf)
        buf[idx++] = b;
      else
        idx = 0; // too long: drop it
      continue;
    }
    if (idx > 0) { // 0x00 = end of frame
      size_t n = cobs_decode(buf, idx, raw);
      if (n >= 6 + 1 + 2) {
        uint16_t rx = (uint16_t)(raw[n - 2] | (raw[n - 1] << 8));
        if (rx == crc16_ccitt(raw, n - 2))
          comms_send(raw, raw + 6, n - 8); // first 6 bytes = destination MAC
      }
    }
    idx = 0;
  }
}

void app_main(void) {
  ESP_ERROR_CHECK(nvs_flash_init());
  const uart_config_t uc = {
      .baud_rate = 921600,
      .data_bits = UART_DATA_8_BITS,
      .parity = UART_PARITY_DISABLE,
      .stop_bits = UART_STOP_BITS_1,
      .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
      .source_clk = UART_SCLK_DEFAULT,
  };
  ESP_ERROR_CHECK(uart_driver_install(PC_UART, 1024, 1024, 0, NULL, 0));
  ESP_ERROR_CHECK(uart_param_config(PC_UART, &uc));
  ESP_ERROR_CHECK(comms_init(CHANNEL));
  xTaskCreate(pc_rx_task, "pc_rx", 4096, NULL, 5, NULL);

  comms_rx_t m;
  for (;;) {
    if (comms_recv(&m, 1000))
      send_to_pc(m.src, m.data, m.len);
  }
}
