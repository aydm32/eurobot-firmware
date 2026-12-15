#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_strip.h"

// DevKitC-1 v1.0: GPIO48, v1.1: GPIO38
#define LED_GPIO 38

static const char *TAG = "s3_test";

void app_main(void) {
  esp_chip_info_t info;
  esp_chip_info(&info);
  uint32_t flash_size = 0;
  esp_flash_get_size(NULL, &flash_size);
  ESP_LOGI(TAG, "Target: %s, cores: %d, rev: v%d.%d", CONFIG_IDF_TARGET,
           info.cores, info.revision / 100, info.revision % 100);
  ESP_LOGI(TAG, "Flash: %lu MB, free heap: %lu bytes",
           (unsigned long)(flash_size / (1024 * 1024)),
           (unsigned long)esp_get_free_heap_size());

  led_strip_config_t strip_cfg = {
      .strip_gpio_num = LED_GPIO,
      .max_leds = 1,
  };
  led_strip_rmt_config_t rmt_cfg = {
      .resolution_hz = 10 * 1000 * 1000,
  };
  led_strip_handle_t strip;
  ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_cfg, &rmt_cfg, &strip));

  const uint8_t colors[3][3] = {{32, 0, 0}, {0, 32, 0}, {0, 0, 32}};
  int i = 0;
  uint32_t count = 0;

  while (1) {
    led_strip_set_pixel(strip, 0, colors[i][0], colors[i][1], colors[i][2]);
    led_strip_refresh(strip);
    ESP_LOGI(TAG, "tick %lu (color %d)", (unsigned long)count++, i);
    i = (i + 1) % 3;
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}
