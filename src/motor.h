#pragma once

#ifndef _EM_MOTOR_H_
#define _EM_MOTOR_H_

/**
 * @file motor.h
 */

#include <WString.h>

#include <cstdint>

#include "esp_arduino_version.h"

#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
#define EM_MCPWM_USE_NEW_API 1
#include "driver/mcpwm_prelude.h"
#else
#define EM_MCPWM_USE_NEW_API 0
#include "driver/mcpwm.h"
#endif

namespace em {
/**
 * @~Chinese
 * @class Motor
 * @brief 两路PWM电机驱动类
 */
/**
 * @~English
 * @class Motor
 * @brief A two-channel PWM motor driver class.
 */
class Motor {
 public:
  /**
   * @~Chinese
   * @brief PWM的分辨率，决定了PWM占空比可调节的精细程度，单位为位，这里设置为10位。
   */
  /**
   * @~English
   * @brief The resolution of PWM, which determines the fine-tuning level of the PWM duty cycle, in bits. Here it is set to 10
   * bits.
   */
  static constexpr uint8_t kPwmResolution = 10;
  /**
   * @~Chinese
   * @brief PWM的频率，单位为赫兹，这里设置为75000赫兹，用于控制电机驱动的PWM信号频率。
   */
  /**
   * @~English
   * @brief The frequency of PWM, in Hertz. Here it is set to 75000 Hz, used to control the frequency of the PWM signal for
   * motor driving.
   */
  static constexpr uint32_t kPwmFrequency = 75000;

  static_assert(kPwmResolution > 1);
  /**
   * @~Chinese
   * @brief 根据PWM分辨率计算出的最大PWM占空比数值。
   */
  /**
   * @~English
   * @brief The maximum PWM duty cycle value calculated based on the PWM resolution.
   */
  static constexpr int16_t kMaxPwmDuty = (1 << kPwmResolution) - 1;

  /**
   * @~Chinese
   * @brief 构造函数，用于创建一个 Motor 对象。
   * @note 该构造函数仅在ESP32 Arduino Core版本大于等于3.0.0时有效，3.0.0以下版本请使用 @ref Motor(const uint8_t, const
   * uint8_t, const uint8_t, const uint8_t)
   * @param[in] positive_pin 电机正极引脚编号。
   * @param[in] negative_pin 电机负极引脚编号。
   */
  /**
   * @~English
   * @brief Constructor for creating an Motor object.
   * @note This constructor is only valid when the ESP32 Arduino Core version is greater than or equal to 3.0.0. For versions
   * below 3.0.0, please use @ref Motor(const uint8_t, const uint8_t, const uint8_t, const uint8_t)
   * @param[in] positive_pin The pin number of the motor's positive pole.
   * @param[in] negative_pin The pin number of the motor's negative pole.
   */
  explicit Motor(const uint8_t positive_pin, const uint8_t negative_pin);

  /**
   * @~Chinese
   * @brief 构造函数，用于创建一个 Motor 对象。
   * @note 此类会使用ESP32的MCPWM外设产生PWM波形驱动电机，在ESP32 Arduino Core版本小于3.0.0时，ESP32 Arduino
   * Core不会管理MCPWM通道，需要用户指定每个电机使用的MCPWM单元（unit)和定时器（timer)，
   * 所以必须使用该构造函数构造对象，第2个参数为MCPWM单元编号（0或1），第4个参数为定时器编号（0、1或2），
   * 二者共同决定使用哪一对A/B输出，例如unit0+timer0对应PWM0A、pwm0B,
   * 每个电机必须独占一个（unit，timer）组合，请勿重复使用，最多支持6路电机。
   * 关于MCPWM的说明请查阅官网：经典API（Core < 3.0.0 / IDF 4.4.x）请参考
   * @ref https://docs.espressif.com/projects/esp-idf/zh_CN/v4.4.5/esp32/api-reference/peripherals/mcpwm.html
   * 新版API（Core >= 3.0.0 / IDF 5.x及以上）请参考
   * @ref https://docs.espressif.com/projects/esp-idf/zh_CN/v6.1.1/esp32/api-reference/peripherals/mcpwm.html
   * @param[in] positive_pin 电机正极引脚编号。
   * @param[in] positive_pin_mcpwm_unit MCPWM单元编号
   * 取0或1，详情请查阅官方文档： @ref
   * https://docs.espressif.com/projects/esp-idf/zh_CN/v4.4.5/esp32/api-reference/peripherals/mcpwm.html
   * @param[in] negative_pin 电机负极引脚编号。
   * @param[in] negative_pin_mcpwm_timer MCPWM定时器编号
   * 取0或1或2，详情请查阅官方文档： @ref
   * https://docs.espressif.com/projects/esp-idf/zh_CN/v4.4.5/esp32/api-reference/peripherals/mcpwm.html
   */
  /**
   * @~English
   * @brief Constructor for creating a Motor object.
   * @note This class will use the MCPWM (Motor Control PWM) peripheral of ESP32 to generate PWM waveforms to drive the
   * motor. When the ESP32 Arduino Core version is less than 3.0.0, the ESP32 Arduino Core will not manage the MCPWM
   * resources, and the user needs to specify the MCPWM unit and timer used by each motor. Therefore, it is necessary to use
   * this constructor. The 2nd argument is the MCPWM unit number (0 or 1), and the 4th is the timer number (0, 1 or 2).
   * Together they determine which pair of A/B outputs is used; for example, unit0 + timer0 corresponds to PWM0A/PWM0B.
   * Each motor must occupy a unique (unit, timer) pair; please do not reuse them. Up to 6 motors are supported.
   * For the description of MCPWM, please refer to the official website:
   * classic API (Core < 3.0.0 / IDF 4.4.x):
   * @ref https://docs.espressif.com/projects/esp-idf/en/v4.4.5/esp32/api-reference/peripherals/mcpwm.html
   * new API (Core >= 3.0.0 / IDF 5.x and above):
   * @ref https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/api-reference/peripherals/mcpwm.html
   * @param[in] positive_pin The pin number of the motor's positive pole.
   * @param[in] positive_pin_mcpwm_unit The MCPWM unit number, 0 or 1. For more details, please refer to the official
   * documentation: @ref
   * https://docs.espressif.com/projects/esp-idf/en/v4.4.5/esp32/api-reference/peripherals/mcpwm.html
   * @param[in] negative_pin The pin number of the motor's negative pole.
   * @param[in] negative_pin_mcpwm_timer The MCPWM timer number, 0, 1 or 2. For more details, please refer to the official
   * documentation: @ref
   * https://docs.espressif.com/projects/esp-idf/en/v4.4.5/esp32/api-reference/peripherals/mcpwm.html
   */
  explicit Motor(const uint8_t positive_pin,
                 const uint8_t positive_pin_mcpwm_unit,
                 const uint8_t negative_pin,
                 const uint8_t negative_pin_mcpwm_timer);

  ~Motor();

  Motor(const Motor&) = delete;
  Motor& operator=(const Motor&) = delete;

  /**
   * @~Chinese
   * @brief 初始化。
   */
  /**
   * @~English
   * @brief Initialize.
   */
  void Init();

  /**
   * @~Chinese
   * @brief 直接设置电机的PWM占空比。
   * @param[in] pwm_duty PWM占空比（取值范围 -1023到1023）。正数代表正转，负数代表反转。
   */
  /**
   * @~English
   * @brief Set motor PWM directly.
   * @param[in] pwm_duty The duty cycle of PWM (the value range is from -1023 to 1023). A positive number represents forward
   * rotation, and a negative number represents revers
   * e rotation.
   */
  void RunPwmDuty(const int16_t pwm_duty);

  /**
   * @~Chinese
   * @brief 获取电机驱动器的PWM占空比。
   * @return PWM占空比（取值范围 -1023到1023）。正数代表正转，负数代表反转。
   */
  /**
   * @~English
   * @brief Get the PWM pwm_duty cycle of the motor driver.
   * @return The duty cycle of PWM (the value range is from -1023 to 1023). A positive number represents forward
   * rotation, and a negative number represents reverse rotation.
   */
  int16_t PwmDuty() const;

  /**
   * @~Chinese
   * @brief 停止电机运行。
   */
  /**
   * @~English
   * @brief Stop motor.
   */
  void Stop();

 private:
  const uint8_t positive_pin_ = 0xFF;
  const uint8_t negative_pin_ = 0xFF;
  int16_t pwm_duty_ = 0;

#if EM_MCPWM_USE_NEW_API
  int group_id_ = 0;
  uint32_t period_ticks_ = 0;

  mcpwm_timer_handle_t timer_ = nullptr;
  mcpwm_oper_handle_t oper_ = nullptr;
  mcpwm_cmpr_handle_t cmp_a_ = nullptr;
  mcpwm_cmpr_handle_t cmp_b_ = nullptr;
  mcpwm_gen_handle_t gen_a_ = nullptr;
  mcpwm_gen_handle_t gen_b_ = nullptr;

  void ApplyPwm_(const uint32_t ticks_a, const uint32_t ticks_b);

#else
  mcpwm_unit_t unit_ = MCPWM_UNIT_0;
  mcpwm_timer_t timer_ = MCPWM_TIMER_0;
  void ApplyPwm_(const float duty_a, const float duty_b);
#endif
};
}  // namespace em

#endif