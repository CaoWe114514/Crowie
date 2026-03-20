/**
  ******************************************************************************
  * @file           : motor_config.h
  * @brief          : Motor driver configuration parameters
  *                   电机驱动配置参数 - 移植时只需修改此文件
  ******************************************************************************
  */

#ifndef __MOTOR_CONFIG_H
#define __MOTOR_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/*============================================================================
 *                    硬件资源配置 (根据实际硬件修改)
 *============================================================================*/

/* 左轮电机配置 */
#define MOTOR_LEFT_PWM_TIM          (&htim4)
#define MOTOR_LEFT_PWM_CHANNEL      TIM_CHANNEL_3
#define MOTOR_LEFT_DIR_PORT1        AIN1_GPIO_Port
#define MOTOR_LEFT_DIR_PIN1         AIN1_Pin
#define MOTOR_LEFT_DIR_PORT2        AIN2_GPIO_Port
#define MOTOR_LEFT_DIR_PIN2         AIN2_Pin
#define MOTOR_LEFT_ENCODER_TIM      (&htim1)
#define MOTOR_LEFT_ENCODER_CHANNELS TIM_CHANNEL_ALL

/* 右轮电机配置 */
#define MOTOR_RIGHT_PWM_TIM         (&htim4)
#define MOTOR_RIGHT_PWM_CHANNEL     TIM_CHANNEL_4
#define MOTOR_RIGHT_DIR_PORT1       BIN1_GPIO_Port
#define MOTOR_RIGHT_DIR_PIN1        BIN1_Pin
#define MOTOR_RIGHT_DIR_PORT2       BIN2_GPIO_Port
#define MOTOR_RIGHT_DIR_PIN2        BIN2_Pin
#define MOTOR_RIGHT_ENCODER_TIM     (&htim2)
#define MOTOR_RIGHT_ENCODER_CHANNELS TIM_CHANNEL_ALL

/*============================================================================
 *                    电机控制参数配置
 *============================================================================*/

/* PWM 配置 */
#define MOTOR_PWM_MAX               (1000U)     // PWM 最大值 (根据定时器重装载值调整)
#define MOTOR_PWM_MIN               (0U)        // PWM 最小值

/* 速度配置 */
#define MOTOR_SPEED_MAX             (1000.0f)   // 最大目标速度 (编码器计数/控制周期)
#define MOTOR_SPEED_MIN             (-1000.0f)  // 最小目标速度

/* PID 控制参数 (默认值，可运行时调整) */
#define MOTOR_PID_KP_DEFAULT        (2.0f)      // 比例系数
#define MOTOR_PID_KI_DEFAULT        (0.1f)      // 积分系数
#define MOTOR_PID_KD_DEFAULT        (0.0f)      // 微分系数
#define MOTOR_PID_INTEGRAL_LIMIT    (999.0f)    // 积分限幅
#define MOTOR_PID_OUTPUT_LIMIT      (500.0f)    // 输出限幅
#define MOTOR_PID_DEADBAND          (0.0f)      // 死区范围

/* 控制周期配置 */
#define MOTOR_CONTROL_PERIOD_MS     (10U)       // 控制周期 (ms) - 10ms = 100Hz
#define MOTOR_CONTROL_FREQUENCY     (100U)      // 控制频率 (Hz)

/* 死区补偿 (可选，用于克服电机静摩擦力) */
#define MOTOR_DEADZONE_COMPENSATION_ENABLE  (0U)  // 0:禁用，1:启用
#define MOTOR_DEADZONE_VALUE        (10U)       // 死区补偿值 (PWM)

/*============================================================================
 *                    功能开关配置
 *============================================================================*/

/* 编码器清零方式 */
#define MOTOR_ENCODER_RESET_ENABLE  (1U)        // 1:每次读取后清零 (M 法测速)
                                              // 0:不清零 (T 法或 M/T 法)

/* 方向配置 */
#define MOTOR_LEFT_INVERTED         (0U)        // 0:正常方向，1:反向
#define MOTOR_RIGHT_INVERTED        (1U)        // 0:正常方向，1:反向

/* 刹车模式 */
#define MOTOR_BRAKE_MODE_ENABLE     (1U)        // 1:速度为 0 时刹车，0:自由停车
#define MOTOR_BRAKE_PIN_HIGH        (1U)        // 刹车时引脚电平：1=高电平，0=低电平

/*============================================================================
 *                    调试配置
 *============================================================================*/

#define MOTOR_DEBUG_ENABLE          (0U)        // 0:禁能调试输出，1:使能
#define MOTOR_DEBUG_PRINTF          printf    // 调试输出函数

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_CONFIG_H */
