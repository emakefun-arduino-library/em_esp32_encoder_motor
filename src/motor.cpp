/**
 * @file motor.cpp
 */

#include "motor.h"

#include <Arduino.h>

namespace em {

#if EM_MCPWM_USE_NEW_API
namespace {
uint8_t NextGroupId() {
  static uint8_t s_alloc = 0;
  return s_alloc++ % 2;
}

constexpr uint32_t kTimerResolutionHz = 80000000;
}  // namespace

Motor::Motor(const uint8_t positive_pin, const uint8_t negative_pin)
    : positive_pin_(positive_pin), negative_pin_(negative_pin), group_id_(NextGroupId()) {
}

Motor::Motor(const uint8_t positive_pin,
             const uint8_t positive_pin_mcpwm_unit,
             const uint8_t negative_pin,
             const uint8_t negative_pin_mcpwm_timer)
    : positive_pin_(positive_pin), negative_pin_(negative_pin), group_id_(NextGroupId()) {
  (void)positive_pin_mcpwm_unit;
  (void)negative_pin_mcpwm_timer;
}

Motor::~Motor() {
  if (gen_a_) mcpwm_del_generator(gen_a_);
  if (gen_b_) mcpwm_del_generator(gen_b_);
  if (cmp_a_) mcpwm_del_comparator(cmp_a_);
  if (cmp_b_) mcpwm_del_comparator(cmp_b_);
  if (oper_) mcpwm_del_operator(oper_);
  if (timer_) mcpwm_del_timer(timer_);
}

void Motor::Init() {
  if (timer_ != nullptr) {
    return;
  }

  period_ticks_ = kTimerResolutionHz / static_cast<uint32_t>(kPwmFrequency);

  mcpwm_timer_config_t timer_config = {};
  timer_config.group_id = group_id_;
  timer_config.clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT;
  timer_config.resolution_hz = kTimerResolutionHz;
  timer_config.period_ticks = period_ticks_;
  timer_config.count_mode = MCPWM_TIMER_COUNT_MODE_UP;
  ESP_ERROR_CHECK(mcpwm_new_timer(&timer_config, &timer_));

  mcpwm_operator_config_t oper_config = {};
  oper_config.group_id = group_id_;
  ESP_ERROR_CHECK(mcpwm_new_operator(&oper_config, &oper_));
  ESP_ERROR_CHECK(mcpwm_operator_connect_timer(oper_, timer_));

  mcpwm_comparator_config_t cmp_config = {};
  cmp_config.flags.update_cmp_on_tez = true;
  ESP_ERROR_CHECK(mcpwm_new_comparator(oper_, &cmp_config, &cmp_a_));
  ESP_ERROR_CHECK(mcpwm_new_comparator(oper_, &cmp_config, &cmp_b_));

  mcpwm_generator_config_t gen_a_config = {};
  gen_a_config.gen_gpio_num = static_cast<int>(positive_pin_);
  ESP_ERROR_CHECK(mcpwm_new_generator(oper_, &gen_a_config, &gen_a_));

  mcpwm_generator_config_t gen_b_config = {};
  gen_b_config.gen_gpio_num = static_cast<int>(negative_pin_);
  ESP_ERROR_CHECK(mcpwm_new_generator(oper_, &gen_b_config, &gen_b_));

  ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(
      gen_a_, MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)));
  ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(
      gen_a_, MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, cmp_a_, MCPWM_GEN_ACTION_LOW)));
  ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(
      gen_b_, MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)));
  ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(
      gen_b_, MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, cmp_b_, MCPWM_GEN_ACTION_LOW)));

  ESP_ERROR_CHECK(mcpwm_timer_enable(timer_));
  ESP_ERROR_CHECK(mcpwm_timer_start_stop(timer_, MCPWM_TIMER_START_NO_STOP));
  Stop();
}

void Motor::ApplyPwm_(const uint32_t ticks_a, const uint32_t ticks_b) {
  if (timer_ == nullptr) {
    return;
  }
  ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(cmp_a_, ticks_a));
  ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(cmp_b_, ticks_b));
}

void Motor::RunPwmDuty(const int16_t pwm_duty) {
  pwm_duty_ = constrain(pwm_duty, -kMaxPwmDuty, kMaxPwmDuty);
  const uint32_t ticks =
      static_cast<uint32_t>(static_cast<uint32_t>(abs(pwm_duty_)) * period_ticks_ / static_cast<uint32_t>(kMaxPwmDuty));
  if (pwm_duty_ >= 0) {
    ApplyPwm_(ticks, 0);
  } else {
    ApplyPwm_(0, ticks);
  }
}

int16_t Motor::PwmDuty() const {
  return pwm_duty_;
}

void Motor::Stop() {
  pwm_duty_ = 0;
  ApplyPwm_(period_ticks_, period_ticks_);
}

#else
namespace {
void PinsToSignals(const mcpwm_timer_t timer, mcpwm_io_signals_t& sig_a, mcpwm_io_signals_t& sig_b) {
  switch (timer) {
    case MCPWM_TIMER_0:
      sig_a = MCPWM0A;
      sig_b = MCPWM0B;
      break;
    case MCPWM_TIMER_1:
      sig_a = MCPWM1A;
      sig_b = MCPWM1B;
      break;
    default:
      sig_a = MCPWM2A;
      sig_b = MCPWM2B;
      break;
  }
}
}  // namespace

Motor::Motor(const uint8_t positive_pin, const uint8_t negative_pin)
    : positive_pin_(positive_pin), negative_pin_(negative_pin) {
  static uint8_t s_alloc = 0;
  const uint8_t idx = s_alloc++ % 6;
  unit_ = (idx < 3) ? MCPWM_UNIT_0 : MCPWM_UNIT_1;
  timer_ = static_cast<mcpwm_timer_t>(idx % 3);
}

Motor::Motor(const uint8_t positive_pin,
             const uint8_t positive_pin_mcpwm_unit,
             const uint8_t negative_pin,
             const uint8_t negative_pin_mcpwm_timer)
    : positive_pin_(positive_pin),
      negative_pin_(negative_pin),
      unit_(positive_pin_mcpwm_unit <= 1 ? static_cast<mcpwm_unit_t>(positive_pin_mcpwm_unit) : MCPWM_UNIT_0),
      timer_(negative_pin_mcpwm_timer <= 2 ? static_cast<mcpwm_timer_t>(negative_pin_mcpwm_timer) : MCPWM_TIMER_0) {
}

Motor::~Motor() = default;

void Motor::Init() {
  mcpwm_io_signals_t sig_a = {};
  mcpwm_io_signals_t sig_b = {};
  PinsToSignals(timer_, sig_a, sig_b);
  ESP_ERROR_CHECK(mcpwm_gpio_init(unit_, sig_a, positive_pin_));
  ESP_ERROR_CHECK(mcpwm_gpio_init(unit_, sig_b, negative_pin_));

  mcpwm_config_t config = {};
  config.frequency = kPwmFrequency;
  config.cmpr_a = 0;
  config.cmpr_b = 0;
  config.counter_mode = MCPWM_UP_COUNTER;
  config.duty_mode = MCPWM_DUTY_MODE_0;
  ESP_ERROR_CHECK(mcpwm_init(unit_, timer_, &config));

  Stop();
}

void Motor::ApplyPwm_(const float duty_a, const float duty_b) {
  mcpwm_set_duty(unit_, timer_, MCPWM_OPR_A, duty_a);
  mcpwm_set_duty_type(unit_, timer_, MCPWM_OPR_A, MCPWM_DUTY_MODE_0);
  mcpwm_set_duty(unit_, timer_, MCPWM_OPR_B, duty_b);
  mcpwm_set_duty_type(unit_, timer_, MCPWM_OPR_B, MCPWM_DUTY_MODE_0);
}

void Motor::RunPwmDuty(const int16_t pwm_duty) {
  pwm_duty_ = constrain(pwm_duty, -kMaxPwmDuty, kMaxPwmDuty);
  const float duty = 100.0f * static_cast<float>(abs(pwm_duty_)) / static_cast<float>(kMaxPwmDuty);
  if (pwm_duty_ >= 0) {
    ApplyPwm_(duty, 0.0f);
  } else {
    ApplyPwm_(0.0f, duty);
  }
}

int16_t Motor::PwmDuty() const {
  return pwm_duty_;
}

void Motor::Stop() {
  pwm_duty_ = 0;
  ApplyPwm_(100.0f, 100.0f);
}
#endif
}  // namespace em