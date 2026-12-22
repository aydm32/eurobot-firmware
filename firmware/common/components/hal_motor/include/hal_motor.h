#pragma once
#include "driver/mcpwm_prelude.h"
#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

typedef enum { MOTOR_LEFT, MOTOR_RIGHT, MOTOR_COUNT } motor_side_t;

typedef struct {
  int in1, in2;
  uint8_t inverted;
  float deadband;
} motor_cfg_t;

typedef struct {
  mcpwm_cmpr_handle_t cmp[2]; // [0] = in1, [1] = in2
  mcpwm_gen_handle_t gen[2];
  int8_t active; // input that carries PWM: 0, 1 or -1 (none)
} motor_t;

esp_err_t motor_init(const motor_cfg_t cfg[MOTOR_COUNT]);
void motor_set(motor_side_t side, float u);
void motor_stop(void);
void motor_enable(void);
