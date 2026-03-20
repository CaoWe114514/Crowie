/**
  ******************************************************************************
  * @file           : motor_control.h
  * @brief          : Motor control layer with PID closed-loop control
  *                   电机控制层 - 带 PID 闭环控制
  ******************************************************************************
  */

#ifndef __MOTOR_CONTROL_H
#define __MOTOR_CONTROL_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "motor_driver.h"
#include "pid.h"
#include <stdint.h>
#include <stdbool.h>

/*============================================================================
 *                    类型定义
 *============================================================================*/

/**
  * @brief  电机控制模式
  */
typedef enum {
    MOTOR_CONTROL_MODE_OPENLOOP = 0,    // 开环控制 (直接 PWM)
    MOTOR_CONTROL_MODE_SPEED,           // 速度闭环控制
    MOTOR_CONTROL_MODE_POSITION         // 位置闭环控制 (可选)
} Motor_ControlMode_TypeDef;

/**
  * @brief  电机控制对象结构体
  */
typedef struct {
    /* 底层驱动 */
    Motor_Driver_TypeDef *Driver;
    
    /* PID 控制器 */
    PID_TypeDef PID;
    
    /* 控制参数 */
    Motor_ControlMode_TypeDef ControlMode;
    float TargetSpeed;
    float TargetPosition;
    float ActualSpeed;
    float ActualPosition;
    
    /* 状态标志 */
    bool Enabled;
    bool FaultFlag;
    
    /* 统计信息 */
    uint32_t ControlCycleCount;
    uint32_t FaultCount;
} Motor_Control_TypeDef;

/*============================================================================
 *                    函数声明
 *============================================================================*/

/* 初始化与配置 */
HAL_StatusTypeDef Motor_ControlInit(Motor_Control_TypeDef *motor, Motor_Channel_TypeDef channel);
HAL_StatusTypeDef Motor_ControlDeInit(Motor_Control_TypeDef *motor);
void Motor_ControlSetPID(Motor_Control_TypeDef *motor, float kp, float ki, float kd);
void Motor_ControlSetMode(Motor_Control_TypeDef *motor, Motor_ControlMode_TypeDef mode);

/* 控制接口 */
HAL_StatusTypeDef Motor_ControlSetSpeed(Motor_Control_TypeDef *motor, float speed);
HAL_StatusTypeDef Motor_ControlSetPosition(Motor_Control_TypeDef *motor, float position);
HAL_StatusTypeDef Motor_ControlSetPWM(Motor_Control_TypeDef *motor, int16_t pwm);
HAL_StatusTypeDef Motor_ControlStop(Motor_Control_TypeDef *motor);

/* 控制循环 (需在定时任务中调用) */
HAL_StatusTypeDef Motor_ControlLoop(Motor_Control_TypeDef *motor);

/* 状态查询 */
float Motor_ControlGetSpeed(Motor_Control_TypeDef *motor);
float Motor_ControlGetTargetSpeed(Motor_Control_TypeDef *motor);
Motor_State_TypeDef Motor_ControlGetState(Motor_Control_TypeDef *motor);
bool Motor_ControlIsFault(Motor_Control_TypeDef *motor);

/* 使能/禁能 */
HAL_StatusTypeDef Motor_ControlEnable(Motor_Control_TypeDef *motor);
HAL_StatusTypeDef Motor_ControlDisable(Motor_Control_TypeDef *motor);

/* 故障处理 */
void Motor_ControlClearFault(Motor_Control_TypeDef *motor);
void Motor_ControlSetFault(Motor_Control_TypeDef *motor);

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_CONTROL_H */
