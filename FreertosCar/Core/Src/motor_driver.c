/**
  ******************************************************************************
  * @file           : motor_driver.c
  * @brief          : Motor driver hardware abstraction layer implementation
  *                   电机驱动硬件抽象层实现
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "motor_driver.h"
#include "motor_config.h"
#include <string.h>

/* Private variables ---------------------------------------------------------*/

/**
  * @brief  左轮电机硬件配置
  */
static Motor_HardwareConfig_TypeDef leftMotorHardware = {
    .PwmTimInstance    = MOTOR_LEFT_PWM_TIM->Instance,
    .PwmTimHandle      = MOTOR_LEFT_PWM_TIM,
    .PwmChannel        = MOTOR_LEFT_PWM_CHANNEL,
    .DirPort1          = MOTOR_LEFT_DIR_PORT1,
    .DirPin1           = MOTOR_LEFT_DIR_PIN1,
    .DirPort2          = MOTOR_LEFT_DIR_PORT2,
    .DirPin2           = MOTOR_LEFT_DIR_PIN2,
    .EncoderTimHandle  = MOTOR_LEFT_ENCODER_TIM,
    .EncoderChannels   = MOTOR_LEFT_ENCODER_CHANNELS,
    .Inverted          = (bool)MOTOR_LEFT_INVERTED
};

/**
  * @brief  右轮电机硬件配置
  */
static Motor_HardwareConfig_TypeDef rightMotorHardware = {
    .PwmTimInstance    = MOTOR_RIGHT_PWM_TIM->Instance,
    .PwmTimHandle      = MOTOR_RIGHT_PWM_TIM,
    .PwmChannel        = MOTOR_RIGHT_PWM_CHANNEL,
    .DirPort1          = MOTOR_RIGHT_DIR_PORT1,
    .DirPin1           = MOTOR_RIGHT_DIR_PIN1,
    .DirPort2          = MOTOR_RIGHT_DIR_PORT2,
    .DirPin2           = MOTOR_RIGHT_DIR_PIN2,
    .EncoderTimHandle  = MOTOR_RIGHT_ENCODER_TIM,
    .EncoderChannels   = MOTOR_RIGHT_ENCODER_CHANNELS,
    .Inverted          = (bool)MOTOR_RIGHT_INVERTED
};

/**
  * @brief  左轮电机驱动对象
  */
static Motor_Driver_TypeDef leftMotorDriver = {
    .Channel        = MOTOR_CHANNEL_LEFT,
    .HardwareConfig = &leftMotorHardware,
    .State          = MOTOR_STATE_STOPPED,
    .PwmValue       = 0,
    .EncoderCount   = 0,
    .Initialized    = false
};

/**
  * @brief  右轮电机驱动对象
  */
static Motor_Driver_TypeDef rightMotorDriver = {
    .Channel        = MOTOR_CHANNEL_RIGHT,
    .HardwareConfig = &rightMotorHardware,
    .State          = MOTOR_STATE_STOPPED,
    .PwmValue       = 0,
    .EncoderCount   = 0,
    .Initialized    = false
};

/* Private function prototypes -----------------------------------------------*/

static void Motor_SetDirection(Motor_Driver_TypeDef *motor, int16_t pwm);
static void Motor_UpdatePWM(Motor_Driver_TypeDef *motor, uint16_t pwm_value);

/* Exported functions --------------------------------------------------------*/

/**
  * @brief  初始化电机驱动
  * @param  motor: 电机驱动对象指针
  * @param  channel: 电机通道
  * @retval HAL 状态
  */
HAL_StatusTypeDef Motor_DriverInit(Motor_Driver_TypeDef *motor, Motor_Channel_TypeDef channel)
{
    if (motor == NULL) {
        return HAL_ERROR;
    }

    /* 根据通道选择硬件配置 */
    if (channel == MOTOR_CHANNEL_LEFT) {
        motor->HardwareConfig = &leftMotorHardware;
    } else if (channel == MOTOR_CHANNEL_RIGHT) {
        motor->HardwareConfig = &rightMotorHardware;
    } else {
        return HAL_ERROR;
    }

    motor->Channel = channel;
    motor->State = MOTOR_STATE_STOPPED;
    motor->PwmValue = 0;
    motor->EncoderCount = 0;

    /* 启动 PWM 和编码器 */
    Motor_HAL_StartPWM(motor);
    Motor_HAL_StartEncoder(motor);

    /* 初始状态设置为刹车 */
    Motor_Brake(motor);

    motor->Initialized = true;

#if MOTOR_DEBUG_ENABLE
    MOTOR_DEBUG_PRINTF("[Motor] Channel %d initialized\r\n", channel);
#endif

    return HAL_OK;
}

/**
  * @brief  反初始化电机驱动
  * @param  motor: 电机驱动对象指针
  * @retval HAL 状态
  */
HAL_StatusTypeDef Motor_DriverDeInit(Motor_Driver_TypeDef *motor)
{
    if (motor == NULL || !motor->Initialized) {
        return HAL_ERROR;
    }

    /* 停止电机 */
    Motor_Stop(motor);

    /* 停止外设 */
    Motor_HAL_StopPWM(motor);
    Motor_HAL_StopEncoder(motor);

    motor->Initialized = false;

#if MOTOR_DEBUG_ENABLE
    MOTOR_DEBUG_PRINTF("[Motor] Channel %d deinitialized\r\n", motor->Channel);
#endif

    return HAL_OK;
}

/**
  * @brief  设置电机 PWM 输出 (带方向控制)
  * @param  motor: 电机驱动对象指针
  * @param  pwm: PWM 值 (正负表示方向，范围：-PWM_MAX ~ +PWM_MAX)
  * @retval HAL 状态
  */
HAL_StatusTypeDef Motor_SetPWM(Motor_Driver_TypeDef *motor, int16_t pwm)
{
    if (motor == NULL || !motor->Initialized) {
        return HAL_ERROR;
    }

    /* 限幅处理 */
    if (pwm > MOTOR_PWM_MAX) {
        pwm = MOTOR_PWM_MAX;
    } else if (pwm < -MOTOR_PWM_MAX) {
        pwm = -MOTOR_PWM_MAX;
    }

    motor->PwmValue = pwm;

    /* 死区补偿处理 */
#if MOTOR_DEADZONE_COMPENSATION_ENABLE
    if (pwm != 0) {
        if (pwm > 0 && pwm < MOTOR_DEADZONE_VALUE) {
            pwm = MOTOR_DEADZONE_VALUE;
        } else if (pwm < 0 && pwm > -MOTOR_DEADZONE_VALUE) {
            pwm = -MOTOR_DEADZONE_VALUE;
        }
    }
#endif

    /* 设置方向 */
    Motor_SetDirection(motor, pwm);

    /* 更新 PWM 占空比 */
    uint16_t pwm_value = (pwm > 0) ? (uint16_t)pwm : (uint16_t)(-pwm);
    Motor_UpdatePWM(motor, pwm_value);

    /* 更新电机状态 */
    if (pwm > 0) {
        motor->State = MOTOR_STATE_FORWARD;
    } else if (pwm < 0) {
        motor->State = MOTOR_STATE_BACKWARD;
    } else {
#if MOTOR_BRAKE_MODE_ENABLE
        motor->State = MOTOR_STATE_BRAKE;
#else
        motor->State = MOTOR_STATE_STOPPED;
#endif
    }

    return HAL_OK;
}

/**
  * @brief  停止电机 (自由停车)
  * @param  motor: 电机驱动对象指针
  * @retval HAL 状态
  */
HAL_StatusTypeDef Motor_Stop(Motor_Driver_TypeDef *motor)
{
    if (motor == NULL || !motor->Initialized) {
        return HAL_ERROR;
    }

    return Motor_SetPWM(motor, 0);
}

/**
  * @brief  电机制动 (能耗制动)
  * @param  motor: 电机驱动对象指针
  * @retval HAL 状态
  */
HAL_StatusTypeDef Motor_Brake(Motor_Driver_TypeDef *motor)
{
    if (motor == NULL || !motor->Initialized) {
        return HAL_ERROR;
    }

    /* 两个方向引脚同时置为有效电平 */
    HAL_GPIO_WritePin(motor->HardwareConfig->DirPort1, motor->HardwareConfig->DirPin1, 
                      MOTOR_BRAKE_PIN_HIGH ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(motor->HardwareConfig->DirPort2, motor->HardwareConfig->DirPin2, 
                      MOTOR_BRAKE_PIN_HIGH ? GPIO_PIN_SET : GPIO_PIN_RESET);

    /* PWM 置零 */
    __HAL_TIM_SET_COMPARE(motor->HardwareConfig->PwmTimHandle, 
                          motor->HardwareConfig->PwmChannel, 0);

    motor->PwmValue = 0;
    motor->State = MOTOR_STATE_BRAKE;

    return HAL_OK;
}

/**
  * @brief  电机滑行停车 (惯性停车)
  * @param  motor: 电机驱动对象指针
  * @retval HAL 状态
  */
HAL_StatusTypeDef Motor_Coast(Motor_Driver_TypeDef *motor)
{
    if (motor == NULL || !motor->Initialized) {
        return HAL_ERROR;
    }

    /* 两个方向引脚同时置为无效电平 */
    HAL_GPIO_WritePin(motor->HardwareConfig->DirPort1, motor->HardwareConfig->DirPin1, 
                      MOTOR_BRAKE_PIN_HIGH ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(motor->HardwareConfig->DirPort2, motor->HardwareConfig->DirPin2, 
                      MOTOR_BRAKE_PIN_HIGH ? GPIO_PIN_RESET : GPIO_PIN_SET);

    /* PWM 置零 */
    __HAL_TIM_SET_COMPARE(motor->HardwareConfig->PwmTimHandle, 
                          motor->HardwareConfig->PwmChannel, 0);

    motor->PwmValue = 0;
    motor->State = MOTOR_STATE_STOPPED;

    return HAL_OK;
}

/**
  * @brief  获取编码器计数值
  * @param  motor: 电机驱动对象指针
  * @retval 编码器计数值 (有符号)
  */
int16_t Motor_GetEncoderCount(Motor_Driver_TypeDef *motor)
{
    if (motor == NULL || !motor->Initialized) {
        return 0;
    }

    uint16_t count = __HAL_TIM_GET_COUNTER(motor->HardwareConfig->EncoderTimHandle);
    
#if MOTOR_ENCODER_RESET_ENABLE
    __HAL_TIM_SET_COUNTER(motor->HardwareConfig->EncoderTimHandle, 0);
#endif

    motor->EncoderCount = (int16_t)count;

    /* 方向反转处理 */
    if (motor->HardwareConfig->Inverted) {
        motor->EncoderCount = -motor->EncoderCount;
    }

    return motor->EncoderCount;
}

/**
  * @brief  重置编码器计数值
  * @param  motor: 电机驱动对象指针
  * @retval None
  */
void Motor_ResetEncoder(Motor_Driver_TypeDef *motor)
{
    if (motor == NULL || !motor->Initialized) {
        return;
    }

    __HAL_TIM_SET_COUNTER(motor->HardwareConfig->EncoderTimHandle, 0);
    motor->EncoderCount = 0;
}

/**
  * @brief  获取电机速度 (编码器计数/控制周期)
  * @param  motor: 电机驱动对象指针
  * @retval 速度值
  */
int16_t Motor_GetSpeed(Motor_Driver_TypeDef *motor)
{
    return Motor_GetEncoderCount(motor);
}

/**
  * @brief  获取电机当前状态
  * @param  motor: 电机驱动对象指针
  * @retval 电机状态
  */
Motor_State_TypeDef Motor_GetState(Motor_Driver_TypeDef *motor)
{
    if (motor == NULL || !motor->Initialized) {
        return MOTOR_STATE_FAULT;
    }

    return motor->State;
}

/**
  * @brief  检查电机是否已初始化
  * @param  motor: 电机驱动对象指针
  * @retval true: 已初始化，false: 未初始化
  */
bool Motor_IsInitialized(Motor_Driver_TypeDef *motor)
{
    if (motor == NULL) {
        return false;
    }

    return motor->Initialized;
}

/* Private functions ---------------------------------------------------------*/

/**
  * @brief  设置电机方向
  * @param  motor: 电机驱动对象指针
  * @param  pwm: PWM 值 (正负表示方向)
  * @retval None
  */
static void Motor_SetDirection(Motor_Driver_TypeDef *motor, int16_t pwm)
{
    GPIO_PinState pin1_state, pin2_state;

    if (pwm > 0) {
        /* 正转 */
        pin1_state = GPIO_PIN_SET;
        pin2_state = GPIO_PIN_RESET;
    } else if (pwm < 0) {
        /* 反转 */
        pin1_state = GPIO_PIN_RESET;
        pin2_state = GPIO_PIN_SET;
    } else {
        /* 停止/刹车 */
#if MOTOR_BRAKE_MODE_ENABLE
        pin1_state = MOTOR_BRAKE_PIN_HIGH ? GPIO_PIN_SET : GPIO_PIN_RESET;
        pin2_state = MOTOR_BRAKE_PIN_HIGH ? GPIO_PIN_SET : GPIO_PIN_RESET;
#else
        pin1_state = MOTOR_BRAKE_PIN_HIGH ? GPIO_PIN_RESET : GPIO_PIN_SET;
        pin2_state = MOTOR_BRAKE_PIN_HIGH ? GPIO_PIN_RESET : GPIO_PIN_SET;
#endif
    }

    HAL_GPIO_WritePin(motor->HardwareConfig->DirPort1, motor->HardwareConfig->DirPin1, pin1_state);
    HAL_GPIO_WritePin(motor->HardwareConfig->DirPort2, motor->HardwareConfig->DirPin2, pin2_state);
}

/**
  * @brief  更新 PWM 占空比
  * @param  motor: 电机驱动对象指针
  * @param  pwm_value: PWM 值 (0 ~ PWM_MAX)
  * @retval None
  */
static void Motor_UpdatePWM(Motor_Driver_TypeDef *motor, uint16_t pwm_value)
{
    __HAL_TIM_SET_COMPARE(motor->HardwareConfig->PwmTimHandle, 
                          motor->HardwareConfig->PwmChannel, pwm_value);
}

/* Exported variables --------------------------------------------------------*/

/**
  * @brief  全局电机驱动对象指针 (方便外部访问)
  */
Motor_Driver_TypeDef *g_pLeftMotor = &leftMotorDriver;
Motor_Driver_TypeDef *g_pRightMotor = &rightMotorDriver;
