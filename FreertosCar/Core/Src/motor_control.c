/**
  ******************************************************************************
  * @file           : motor_control.c
  * @brief          : Motor control layer with PID closed-loop control implementation
  *                   电机控制层 - 带 PID 闭环控制实现
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "motor_control.h"
#include "motor_config.h"
#include <string.h>

/* Private variables ---------------------------------------------------------*/

/**
  * @brief  左轮电机控制对象
  */
static Motor_Control_TypeDef leftMotorControl = {
    .Driver        = NULL,
    .ControlMode   = MOTOR_CONTROL_MODE_SPEED,
    .TargetSpeed   = 0.0f,
    .TargetPosition = 0.0f,
    .ActualSpeed   = 0.0f,
    .ActualPosition = 0.0f,
    .Enabled       = false,
    .FaultFlag     = false,
    .ControlCycleCount = 0,
    .FaultCount    = 0
};

/**
  * @brief  右轮电机控制对象
  */
static Motor_Control_TypeDef rightMotorControl = {
    .Driver        = NULL,
    .ControlMode   = MOTOR_CONTROL_MODE_SPEED,
    .TargetSpeed   = 0.0f,
    .TargetPosition = 0.0f,
    .ActualSpeed   = 0.0f,
    .ActualPosition = 0.0f,
    .Enabled       = false,
    .FaultFlag     = false,
    .ControlCycleCount = 0,
    .FaultCount    = 0
};

/* Exported functions --------------------------------------------------------*/

/**
  * @brief  初始化电机控制层
  * @param  motor: 电机控制对象指针
  * @param  channel: 电机通道
  * @retval HAL 状态
  */
HAL_StatusTypeDef Motor_ControlInit(Motor_Control_TypeDef *motor, Motor_Channel_TypeDef channel)
{
    if (motor == NULL) {
        return HAL_ERROR;
    }

    /* 选择对应的控制对象 */
    if (channel == MOTOR_CHANNEL_LEFT) {
        motor = &leftMotorControl;
    } else if (channel == MOTOR_CHANNEL_RIGHT) {
        motor = &rightMotorControl;
    } else {
        return HAL_ERROR;
    }

    /* 初始化底层驱动 */
    if (channel == MOTOR_CHANNEL_LEFT) {
        motor->Driver = &leftMotorControl.Driver;
    } else {
        motor->Driver = &rightMotorControl.Driver;
    }

    if (Motor_DriverInit(motor->Driver, channel) != HAL_OK) {
#if MOTOR_DEBUG_ENABLE
        MOTOR_DEBUG_PRINTF("[Motor Control] Channel %d driver init failed\r\n", channel);
#endif
        return HAL_ERROR;
    }

    /* 初始化 PID 控制器 */
    PID_Init(&motor->PID, 
             MOTOR_PID_KP_DEFAULT, 
             MOTOR_PID_KI_DEFAULT, 
             MOTOR_PID_KD_DEFAULT,
             MOTOR_PID_OUTPUT_LIMIT, 
             MOTOR_PID_INTEGRAL_LIMIT);

    motor->ControlMode = MOTOR_CONTROL_MODE_SPEED;
    motor->TargetSpeed = 0.0f;
    motor->ActualSpeed = 0.0f;
    motor->Enabled = false;
    motor->FaultFlag = false;
    motor->ControlCycleCount = 0;
    motor->FaultCount = 0;

#if MOTOR_DEBUG_ENABLE
    MOTOR_DEBUG_PRINTF("[Motor Control] Channel %d initialized\r\n", channel);
#endif

    return HAL_OK;
}

/**
  * @brief  反初始化电机控制层
  * @param  motor: 电机控制对象指针
  * @retval HAL 状态
  */
HAL_StatusTypeDef Motor_ControlDeInit(Motor_Control_TypeDef *motor)
{
    if (motor == NULL) {
        return HAL_ERROR;
    }

    /* 禁用电机 */
    Motor_ControlDisable(motor);

    /* 反初始化底层驱动 */
    if (Motor_DriverDeInit(motor->Driver) != HAL_OK) {
        return HAL_ERROR;
    }

    motor->Driver = NULL;

    return HAL_OK;
}

/**
  * @brief  设置 PID 参数
  * @param  motor: 电机控制对象指针
  * @param  kp: 比例系数
  * @param  ki: 积分系数
  * @param  kd: 微分系数
  * @retval None
  */
void Motor_ControlSetPID(Motor_Control_TypeDef *motor, float kp, float ki, float kd)
{
    if (motor == NULL || motor->Driver == NULL) {
        return;
    }

    motor->PID.Kp = kp;
    motor->PID.Ki = ki;
    motor->PID.Kd = kd;

#if MOTOR_DEBUG_ENABLE
    MOTOR_DEBUG_PRINTF("[Motor Control] PID updated: Kp=%.2f, Ki=%.2f, Kd=%.2f\r\n", kp, ki, kd);
#endif
}

/**
  * @brief  设置控制模式
  * @param  motor: 电机控制对象指针
  * @param  mode: 控制模式
  * @retval None
  */
void Motor_ControlSetMode(Motor_Control_TypeDef *motor, Motor_ControlMode_TypeDef mode)
{
    if (motor == NULL || motor->Driver == NULL) {
        return;
    }

    motor->ControlMode = mode;

#if MOTOR_DEBUG_ENABLE
    MOTOR_DEBUG_PRINTF("[Motor Control] Mode changed to %d\r\n", mode);
#endif
}

/**
  * @brief  设置目标速度
  * @param  motor: 电机控制对象指针
  * @param  speed: 目标速度值
  * @retval HAL 状态
  */
HAL_StatusTypeDef Motor_ControlSetSpeed(Motor_Control_TypeDef *motor, float speed)
{
    if (motor == NULL || motor->Driver == NULL) {
        return HAL_ERROR;
    }

    /* 限幅处理 */
    if (speed > MOTOR_SPEED_MAX) {
        speed = MOTOR_SPEED_MAX;
    } else if (speed < MOTOR_SPEED_MIN) {
        speed = MOTOR_SPEED_MIN;
    }

    motor->TargetSpeed = speed;

    /* 如果禁用了 PID，直接设置为 0 */
    if (!motor->Enabled) {
        motor->TargetSpeed = 0.0f;
    }

    return HAL_OK;
}

/**
  * @brief  设置目标位置 (位置模式使用)
  * @param  motor: 电机控制对象指针
  * @param  position: 目标位置
  * @retval HAL 状态
  */
HAL_StatusTypeDef Motor_ControlSetPosition(Motor_Control_TypeDef *motor, float position)
{
    if (motor == NULL || motor->Driver == NULL) {
        return HAL_ERROR;
    }

    motor->TargetPosition = position;

    return HAL_OK;
}

/**
  * @brief  设置 PWM 输出 (开环模式)
  * @param  motor: 电机控制对象指针
  * @param  pwm: PWM 值
  * @retval HAL 状态
  */
HAL_StatusTypeDef Motor_ControlSetPWM(Motor_Control_TypeDef *motor, int16_t pwm)
{
    if (motor == NULL || motor->Driver == NULL) {
        return HAL_ERROR;
    }

    return Motor_SetPWM(motor->Driver, pwm);
}

/**
  * @brief  停止电机
  * @param  motor: 电机控制对象指针
  * @retval HAL 状态
  */
HAL_StatusTypeDef Motor_ControlStop(Motor_Control_TypeDef *motor)
{
    if (motor == NULL || motor->Driver == NULL) {
        return HAL_ERROR;
    }

    motor->TargetSpeed = 0.0f;
    PID_Reset(&motor->PID);

    return Motor_SetPWM(motor->Driver, 0);
}

/**
  * @brief  电机控制循环 (需在定时任务中调用)
  * @param  motor: 电机控制对象指针
  * @retval HAL 状态
  */
HAL_StatusTypeDef Motor_ControlLoop(Motor_Control_TypeDef *motor)
{
    if (motor == NULL || motor->Driver == NULL) {
        return HAL_ERROR;
    }

    /* 故障状态检查 */
    if (motor->FaultFlag) {
        return HAL_ERROR;
    }

    /* 未启用则直接返回 */
    if (!motor->Enabled) {
        return HAL_OK;
    }

    motor->ControlCycleCount++;

    /* 根据控制模式执行不同控制策略 */
    switch (motor->ControlMode) {
        case MOTOR_CONTROL_MODE_SPEED:
        {
            /* 速度闭环控制 */
            motor->ActualSpeed = (float)Motor_GetSpeed(motor->Driver);
            
            /* PID 计算 */
            float pid_output = PID_Compute(&motor->PID, motor->ActualSpeed);
            
            /* 输出到电机驱动 */
            Motor_SetPWM(motor->Driver, (int16_t)pid_output);
            break;
        }

        case MOTOR_CONTROL_MODE_POSITION:
        {
            /* 位置闭环控制 (可选实现) */
            motor->ActualPosition = (float)Motor_GetEncoderCount(motor->Driver);
            
            /* PID 计算 */
            float pid_output = PID_Compute(&motor->PID, motor->ActualPosition);
            
            /* 输出到电机驱动 */
            Motor_SetPWM(motor->Driver, (int16_t)pid_output);
            break;
        }

        case MOTOR_CONTROL_MODE_OPENLOOP:
        default:
        {
            /* 开环控制 - 直接使用目标值作为 PWM */
            Motor_SetPWM(motor->Driver, (int16_t)motor->TargetSpeed);
            break;
        }
    }

    return HAL_OK;
}

/**
  * @brief  获取实际速度
  * @param  motor: 电机控制对象指针
  * @retval 实际速度值
  */
float Motor_ControlGetSpeed(Motor_Control_TypeDef *motor)
{
    if (motor == NULL || motor->Driver == NULL) {
        return 0.0f;
    }

    return motor->ActualSpeed;
}

/**
  * @brief  获取目标速度
  * @param  motor: 电机控制对象指针
  * @retval 目标速度值
  */
float Motor_ControlGetTargetSpeed(Motor_Control_TypeDef *motor)
{
    if (motor == NULL) {
        return 0.0f;
    }

    return motor->TargetSpeed;
}

/**
  * @brief  获取电机状态
  * @param  motor: 电机控制对象指针
  * @retval 电机状态
  */
Motor_State_TypeDef Motor_ControlGetState(Motor_Control_TypeDef *motor)
{
    if (motor == NULL || motor->Driver == NULL) {
        return MOTOR_STATE_FAULT;
    }

    return Motor_GetState(motor->Driver);
}

/**
  * @brief  检查是否故障
  * @param  motor: 电机控制对象指针
  * @retval true: 故障，false: 正常
  */
bool Motor_ControlIsFault(Motor_Control_TypeDef *motor)
{
    if (motor == NULL) {
        return true;
    }

    return motor->FaultFlag;
}

/**
  * @brief  使能电机控制
  * @param  motor: 电机控制对象指针
  * @retval HAL 状态
  */
HAL_StatusTypeDef Motor_ControlEnable(Motor_Control_TypeDef *motor)
{
    if (motor == NULL || motor->Driver == NULL) {
        return HAL_ERROR;
    }

    if (motor->FaultFlag) {
        return HAL_ERROR;
    }

    motor->Enabled = true;
    PID_Reset(&motor->PID);

#if MOTOR_DEBUG_ENABLE
    MOTOR_DEBUG_PRINTF("[Motor Control] Channel %d enabled\r\n", motor->Driver->Channel);
#endif

    return HAL_OK;
}

/**
  * @brief  禁用电机控制
  * @param  motor: 电机控制对象指针
  * @retval HAL 状态
  */
HAL_StatusTypeDef Motor_ControlDisable(Motor_Control_TypeDef *motor)
{
    if (motor == NULL || motor->Driver == NULL) {
        return HAL_ERROR;
    }

    motor->Enabled = false;
    motor->TargetSpeed = 0.0f;
    PID_Reset(&motor->PID);
    Motor_Stop(motor->Driver);

#if MOTOR_DEBUG_ENABLE
    MOTOR_DEBUG_PRINTF("[Motor Control] Channel %d disabled\r\n", motor->Driver->Channel);
#endif

    return HAL_OK;
}

/**
  * @brief  清除故障标志
  * @param  motor: 电机控制对象指针
  * @retval None
  */
void Motor_ControlClearFault(Motor_Control_TypeDef *motor)
{
    if (motor == NULL) {
        return;
    }

    motor->FaultFlag = false;

#if MOTOR_DEBUG_ENABLE
    MOTOR_DEBUG_PRINTF("[Motor Control] Fault cleared\r\n");
#endif
}

/**
  * @brief  设置故障标志
  * @param  motor: 电机控制对象指针
  * @retval None
  */
void Motor_ControlSetFault(Motor_Control_TypeDef *motor)
{
    if (motor == NULL) {
        return;
    }

    motor->FaultFlag = true;
    motor->FaultCount++;
    motor->Enabled = false;

#if MOTOR_DEBUG_ENABLE
    MOTOR_DEBUG_PRINTF("[Motor Control] Fault set (count: %d)\r\n", motor->FaultCount);
#endif
}

/* Exported variables --------------------------------------------------------*/

/**
  * @brief  全局电机控制对象指针
  */
Motor_Control_TypeDef *g_pLeftMotorControl = &leftMotorControl;
Motor_Control_TypeDef *g_pRightMotorControl = &rightMotorControl;
