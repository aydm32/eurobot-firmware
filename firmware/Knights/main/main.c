#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal_motor.h"

void app_main(void) {
  motor_cfg_t cfg[MOTOR_COUNT] = {
      [MOTOR_LEFT] = {.in1 = 4, .in2 = 5, .inverted = 0, .deadband = 0.0f},
      [MOTOR_RIGHT] = {.in1 = 6, .in2 = 7, .inverted = 0, .deadband = 0.1f},
  };
  ESP_ERROR_CHECK(motor_init(cfg));

  while (1) {
    for (int i = -100; i <= 100; i++) { // ramp from -1.0 to +1.0
      float u = i / 100.0f;
      motor_set(MOTOR_LEFT, u);
      motor_set(MOTOR_RIGHT, -u); // opposite, so you see both
      vTaskDelay(pdMS_TO_TICKS(30));
    }
  }
}
