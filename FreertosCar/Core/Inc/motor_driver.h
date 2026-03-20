/**
  ******************************************************************************
  * @file           : motor_driver.h
  * @brief          : Motor driver hardware abstraction layer
  *                   电机驱动硬件抽象层 - 屏蔽底层硬件差异
  ******************************************************************************
  */

#ifndef __MOTOR_DRIVER_H
#define __MOTOR_DRIVER_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "motor_config.h"
#include <stdint.h>
#include <stdbool.h>

/*============================================================================
 *                    类型定义
 *============================================================================*/

/**
  * @brief  电机通道枚举
  */
typedef enum {
    MOTOR_CHANNEL_LEFT = 0,
    MOTOR_CHANNEL_RIGHT,
    MOTOR_CHANNEL_MAX
} Motor_Channel_TypeDef;

/**
  * @brief  电机运行状态
  */
typedef enum {
    MOTOR_STATE_STOPPED = 0,
    MOTOR_STATE_FORWARD,
    MOTOR_STATE_BACKWARD,
    MOTOR_STATE_BRAKE,
    MOTOR_STATE_FAULT
} Motor_State_TypeDef;

/**
  * @brief  电机硬件配置结构体
  */
typedef struct {
    /* PWM 配置 */
    TIM_TypeDef       *PwmTimInstance;
    TIM_HandleTypeDef *PwmTimHandle;
    uint32_t          PwmChannel;
    
    /* 方向控制 GPIO */
    GPIO_TypeDef      *DirPort1;
    uint16_t          DirPin1;
    GPIO_TypeDef      *DirPort2;
    uint16_t          DirPin2;
    
    /* 编码器配置 */
    TIM_HandleTypeDef *EncoderTimHandle;
    uint32_t          EncoderChannels;
    
    /* 方向反转标志 */
    bool              Inverted;
} Motor_HardwareConfig_TypeDef;

/**
  * @brief  电机驱动对象结构体
  */
typedef struct {
    Motor_Channel_TypeDef         Channel;
    Motor_HardwareConfig_TypeDef  *HardwareConfig;
    Motor_State_TypeDef           State;
    int16_t                       PwmValue;
    int16_t                       EncoderCount;
    bool                          Initialized;
} Motor_Driver_TypeDef;

/*============================================================================
 *                    宏定义
 *============================================================================*/

/* 电机状态检查宏 */
#define MOTOR_IS_STOPPED(motor)     ((motor)->State == MOTOR_STATE_STOPPED)
#define MOTOR_IS_RUNNING(motor)     ((motor)->State != MOTOR_STATE_STOPPED && \
                                     (motor)->State != MOTOR_STATE_FAULT)
#define MOTOR_IS_FAULT(motor)       ((motor)->State == MOTOR_STATE_FAULT)

/*============================================================================
 *                    函数声明
 *============================================================================*/

/* 初始化与反初始化 */
HAL_StatusTypeDef Motor_DriverInit(Motor_Driver_TypeDef *motor, Motor_Channel_TypeDef channel);
HAL_StatusTypeDef Motor_DriverDeInit(Motor_Driver_TypeDef *motor);

/* 电机控制 */
HAL_StatusTypeDef Motor_SetPWM(Motor_Driver_TypeDef *motor, int16_t pwm);
HAL_StatusTypeDef Motor_Stop(Motor_Driver_TypeDef *motor);
HAL_StatusTypeDef Motor_Brake(Motor_Driver_TypeDef *motor);
HAL_StatusTypeDef Motor_Coast(Motor_Driver_TypeDef *motor);

/* 编码器读取 */
int16_t Motor_GetEncoderCount(Motor_Driver_TypeDef *motor);
void Motor_ResetEncoder(Motor_Driver_TypeDef *motor);
int16_t Motor_GetSpeed(Motor_Driver_TypeDef *motor);

/* 状态查询 */
Motor_State_TypeDef Motor_GetState(Motor_Driver_TypeDef *motor);
bool Motor_IsInitialized(Motor_Driver_TypeDef *motor);

/* 硬件抽象层接口 (由 BSP 实现) */
void Motor_HAL_StartPWM(Motor_Driver_TypeDef *motor);
void Motor_HAL_StopPWM(Motor_Driver_TypeDef *motor);
void Motor_HAL_StartEncoder(Motor_Driver_TypeDef *motor);
void Motor_HAL_StopEncoder(Motor_Driver_TypeDef *motor);

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_DRIVER_H */
