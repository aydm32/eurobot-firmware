/**
 *  @file hal_motor.c
 *  @author Mohamed Ayad <mohamed.ayad32@proton.me>
 *  @date 2026-12-19
 */
#include "hal_motor.h"
#include "esp_check.h"
#include <math.h>

#define PWM_RES_HZ 10000000U // 10 MHz timer tick
#define PWM_PERIOD 500       // 500 ticks -> 20 KHz

static const char *TAG = "hal_motor";

static motor_t s_motor[MOTOR_COUNT];
static motor_cfg_t s_cfg[MOTOR_COUNT];
static volatile bool s_stopped;

/**
 * @brief Force both generator pins low and mark the motor as inactive.
 */
static void coast(motor_t *m) {
  mcpwm_generator_set_force_level(m->gen[0], 0, true);
  mcpwm_generator_set_force_level(m->gen[1], 0, true);
  m->active = -1;
}

/**
 * @brief Initialize motor control device in ESP32-S3 (group_id = 0)
 *
 * @details MCPWM is an ESP32-S3 peripherale that controls motor PWM without CPU
 * intervention. It uses this pipeline: Timer -> Operator -> Comparator ->
 * Generator -> Motor.
 *
 * @param[in] cfg Motor configurations for the used motors. Defaults are
 * two: Left and right.
 *
 * @return esp_err_t:
 *  - ESP_OK: Timer created successfully
 *  - ESP_ERR_INVALID_ARG: Invalid argument
 *  - ESP_ERR_NO_MEM: Out of memory
 *  - ESP_ERR_NOT_FOUND: All hardware timers in use
 *  - ESP_FAIL: Other error
 */
esp_err_t motor_init(const motor_cfg_t cfg[MOTOR_COUNT]) {
  mcpwm_timer_handle_t timer;
  mcpwm_timer_config_t tcfg = {
      .group_id = 0,
      .clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT,
      .resolution_hz = PWM_RES_HZ,
      .count_mode = MCPWM_TIMER_COUNT_MODE_UP,
      .period_ticks = PWM_PERIOD,
  };
  ESP_RETURN_ON_ERROR(mcpwm_new_timer(&tcfg, &timer), TAG, "timer");

  for (int i = 0; i < MOTOR_COUNT; i++) {
    s_cfg[i] = cfg[i];

    mcpwm_oper_handle_t oper;
    mcpwm_operator_config_t ocfg = {.group_id = 0};
    ESP_RETURN_ON_ERROR(mcpwm_new_operator(&ocfg, &oper), TAG, "operator");
    ESP_RETURN_ON_ERROR(mcpwm_operator_connect_timer(oper, timer), TAG,
                        "connect");

    const int pins[2] = {cfg[i].in1, cfg[i].in2};

    for (int c = 0; c < 2; c++) {
      mcpwm_comparator_config_t ccfg = {.flags.update_cmp_on_tez = true};
      ESP_RETURN_ON_ERROR(mcpwm_new_comparator(oper, &ccfg, &s_motor[i].cmp[c]),
                          TAG, "comparator");
      mcpwm_generator_config_t gcfg = {.gen_gpio_num = pins[c]};
      ESP_RETURN_ON_ERROR(mcpwm_new_generator(oper, &gcfg, &s_motor[i].gen[c]),
                          TAG, "generator");
      // PWM: pin goes high when the counter restarts, low at the compare value
      ESP_RETURN_ON_ERROR(
          mcpwm_generator_set_actions_on_timer_event(
              s_motor[i].gen[c],
              MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP,
                                           MCPWM_TIMER_EVENT_EMPTY,
                                           MCPWM_GEN_ACTION_HIGH),
              MCPWM_GEN_TIMER_EVENT_ACTION_END()),
          TAG, "timer action");
      ESP_RETURN_ON_ERROR(mcpwm_generator_set_actions_on_compare_event(
                              s_motor[i].gen[c],
                              MCPWM_GEN_COMPARE_EVENT_ACTION(
                                  MCPWM_TIMER_DIRECTION_UP, s_motor[i].cmp[c],
                                  MCPWM_GEN_ACTION_LOW),
                              MCPWM_GEN_COMPARE_EVENT_ACTION_END()),
                          TAG, "compare action");
    }
    coast(&s_motor[i]); // start with both pins low
  }
  ESP_RETURN_ON_ERROR(mcpwm_timer_enable(timer), TAG, "enable");
  ESP_RETURN_ON_ERROR(mcpwm_timer_start_stop(timer, MCPWM_TIMER_START_NO_STOP),
                      TAG, "start");
  return ESP_OK;
}

/**
 * @brief Feed a motor with control input u, where |u| <= 1.
 *
 * @param[in] side Motor enumeration (e.g. MOTOR_RIGHT).
 * @param[in] u    Control input, clamped to [-1, 1].
 */
void motor_set(motor_side_t side, float u) {
  if (s_stopped)
    return;
  if (side >= MOTOR_COUNT)
    return;

  motor_t *m = &s_motor[side];
  const motor_cfg_t *c = &s_cfg[side];

  if (u > 1.0f)
    u = 1.0f;
  if (u < -1.0f)
    u = -1.0f;
  if (c->inverted)
    u = -u;

  float mag = fabsf(u);

  if (mag < 0.001f) { // u = 0 means: stop (coast)
    if (m->active != -1)
      coast(m);
    return;
  }

  // map |u| from (0..1] to (deadband..1]
  float duty = c->deadband + (1.0f - c->deadband) * mag;
  int active = (u > 0.0f) ? 0 : 1;
  int idle = 1 - active;

  mcpwm_comparator_set_compare_value(m->cmp[active],
                                     (uint32_t)(duty * (PWM_PERIOD - 1)));
  if (m->active != active) { // direction changed: swap which pin has PWM
    mcpwm_generator_set_force_level(m->gen[idle], 0, true);    // hold low
    mcpwm_generator_set_force_level(m->gen[active], -1, true); // release -> PWM
    m->active = active;
  }
}

/**
 * @brief Stop all the motors (coasting).
 */
void motor_stop(void) {
  s_stopped = true;
  for (int i = 0; i < MOTOR_COUNT; i++)
    coast(&s_motor[i]);
}

/**
 * @brief Enables the motors by setting s_stopped=false.
 */
void motor_enable(void) { s_stopped = false; }
