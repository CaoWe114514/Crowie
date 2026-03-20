/**
  ******************************************************************************
  * @file           : motor_quick_reference.h
  * @brief          : Quick reference card for motor driver API
  *                   电机驱动 API 快速参考卡
  ******************************************************************************
  */

#ifndef __MOTOR_QUICK_REFERENCE_H
#define __MOTOR_QUICK_REFERENCE_H

/*
================================================================================
                    电机驱动 API 快速参考
================================================================================

文件结构:
  Core/Inc/
    ├── motor_config.h      - 硬件配置 (移植时修改此文件)
    ├── motor_driver.h      - 驱动层 API
    └── motor_control.h     - 控制层 API
  
  Core/Src/
    ├── motor_driver.c      - 驱动层实现
    ├── motor_control.c     - 控制层实现
    └── motor_usage_example.c - 使用示例

================================================================================
                    快速开始 (3 步完成集成)
================================================================================

步骤 1: 在 freertos.c 中添加头文件
--------------------------------------------------------------------------------
#include "motor_control.h"
#include "motor_driver.h"

步骤 2: 在 MX_FREERTOS_Init() 中初始化
--------------------------------------------------------------------------------
void MX_FREERTOS_Init(void) {
  // 初始化电机
  Motor_ControlInit(&g_MotorLeft, MOTOR_CHANNEL_LEFT);
  Motor_ControlInit(&g_MotorRight, MOTOR_CHANNEL_RIGHT);
  
  // 设置 PID 参数
  Motor_ControlSetPID(&g_MotorLeft, 2.0f, 0.1f, 0.05f);
  Motor_ControlSetPID(&g_MotorRight, 2.0f, 0.1f, 0.05f);
  
  // 使能电机
  Motor_ControlEnable(&g_MotorLeft);
  Motor_ControlEnable(&g_MotorRight);
}

步骤 3: 在 MotorFunc 中调用控制循环
--------------------------------------------------------------------------------
void MotorFunc(void *argument) {
  TickType_t xLastWakeTime;
  const TickType_t xFrequency = pdMS_TO_TICKS(10);
  xLastWakeTime = xTaskGetTickCount();
  
  for(;;) {
    Motor_ControlLoop(&g_MotorLeft);
    Motor_ControlLoop(&g_MotorRight);
    vTaskDelayUntil(&xLastWakeTime, xFrequency);
  }
}

================================================================================
                    常用 API (按功能分类)
================================================================================

【速度控制】
--------------------------------------------------------------------------------
// 设置目标速度 (单位：编码器计数/控制周期)
Motor_ControlSetSpeed(&g_MotorLeft, 500.0f);    // 正转
Motor_ControlSetSpeed(&g_MotorLeft, -500.0f);   // 反转
Motor_ControlSetSpeed(&g_MotorLeft, 0.0f);      // 停止

// 获取实际速度
float speed = Motor_ControlGetSpeed(&g_MotorLeft);

// 获取目标速度
float target = Motor_ControlGetTargetSpeed(&g_MotorLeft);

【PID 参数调整】
--------------------------------------------------------------------------------
// 设置 PID 参数
Motor_ControlSetPID(&g_MotorLeft, 
                    2.0f,   // Kp 比例系数
                    0.1f,   // Ki 积分系数
                    0.05f); // Kd 微分系数

【电机启停】
--------------------------------------------------------------------------------
// 使能电机 (开始控制)
Motor_ControlEnable(&g_MotorLeft);

// 禁用电机 (停止控制)
Motor_ControlDisable(&g_MotorLeft);

// 立即停止
Motor_ControlStop(&g_MotorLeft);

【状态查询】
--------------------------------------------------------------------------------
// 获取电机状态
Motor_State_TypeDef state = Motor_ControlGetState(&g_MotorLeft);
// 可能值：MOTOR_STATE_STOPPED, MOTOR_STATE_FORWARD, 
//         MOTOR_STATE_BACKWARD, MOTOR_STATE_BRAKE, MOTOR_STATE_FAULT

// 检查是否故障
bool is_fault = Motor_ControlIsFault(&g_MotorLeft);

// 清除故障
Motor_ControlClearFault(&g_MotorLeft);

【底层驱动 API (直接使用)】
--------------------------------------------------------------------------------
// 直接设置 PWM (开环控制)
Motor_SetPWM(g_pLeftMotor, 500);  // 0 ~ PWM_MAX

// 获取编码器计数
int16_t count = Motor_GetEncoderCount(g_pLeftMotor);

// 重置编码器
Motor_ResetEncoder(g_pLeftMotor);

// 刹车
Motor_Brake(g_pLeftMotor);

// 滑行停车
Motor_Coast(g_pLeftMotor);

================================================================================
                    配置选项 (motor_config.h)
================================================================================

【控制周期】
--------------------------------------------------------------------------------
#define MOTOR_CONTROL_PERIOD_MS     (10U)       // 10ms = 100Hz

【PID 默认参数】
--------------------------------------------------------------------------------
#define MOTOR_PID_KP_DEFAULT        (2.0f)
#define MOTOR_PID_KI_DEFAULT        (0.1f)
#define MOTOR_PID_KD_DEFAULT        (0.0f)

【死区补偿】
--------------------------------------------------------------------------------
#define MOTOR_DEADZONE_COMPENSATION_ENABLE  (0U)  // 0:禁用，1:启用
#define MOTOR_DEADZONE_VALUE        (10U)       // 死区补偿值

【调试输出】
--------------------------------------------------------------------------------
#define MOTOR_DEBUG_ENABLE          (0U)        // 0:禁用，1:启用
#define MOTOR_DEBUG_PRINTF          printf      // 输出函数

【硬件配置示例】
--------------------------------------------------------------------------------
// 左轮
#define MOTOR_LEFT_PWM_TIM          (&htim4)
#define MOTOR_LEFT_PWM_CHANNEL      TIM_CHANNEL_3
#define MOTOR_LEFT_DIR_PORT1        AIN1_GPIO_Port
#define MOTOR_LEFT_DIR_PIN1         AIN1_Pin
#define MOTOR_LEFT_ENCODER_TIM      (&htim1)

// 右轮
#define MOTOR_RIGHT_PWM_TIM         (&htim4)
#define MOTOR_RIGHT_PWM_CHANNEL     TIM_CHANNEL_4
#define MOTOR_RIGHT_DIR_PORT1       BIN1_GPIO_Port
#define MOTOR_RIGHT_DIR_PIN1        BIN1_Pin
#define MOTOR_RIGHT_ENCODER_TIM     (&htim2)

================================================================================
                    典型应用场景
================================================================================

【场景 1: 直线行驶】
--------------------------------------------------------------------------------
Motor_ControlSetSpeed(&g_MotorLeft, 500.0f);
Motor_ControlSetSpeed(&g_MotorRight, 500.0f);

【场景 2: 原地旋转】
--------------------------------------------------------------------------------
Motor_ControlSetSpeed(&g_MotorLeft, 300.0f);
Motor_ControlSetSpeed(&g_MotorRight, -300.0f);

【场景 3: 转弯】
--------------------------------------------------------------------------------
Motor_ControlSetSpeed(&g_MotorLeft, 400.0f);
Motor_ControlSetSpeed(&g_MotorRight, 200.0f);

【场景 4: 紧急停止】
--------------------------------------------------------------------------------
Motor_ControlStop(&g_MotorLeft);
Motor_ControlStop(&g_MotorRight);

【场景 5: 串口遥控接收】
--------------------------------------------------------------------------------
void CommFunc(void *argument) {
  // ... 解析串口协议 ...
  
  if (收到速度命令) {
    Motor_ControlSetSpeed(&g_MotorLeft, (float)v_l);
    Motor_ControlSetSpeed(&g_MotorRight, (float)v_r);
  }
}

【场景 6: PID 参数动态调整】
--------------------------------------------------------------------------------
if (速度响应慢) {
  Motor_ControlSetPID(&g_MotorLeft, 3.0f, 0.15f, 0.05f);
}
if (速度震荡) {
  Motor_ControlSetPID(&g_MotorLeft, 1.5f, 0.08f, 0.02f);
}

================================================================================
                    故障排查
================================================================================

问题：电机不转
--------------------------------------------------------------------------------
1. 检查是否调用了 Motor_ControlEnable()
2. 检查硬件配置是否正确 (motor_config.h)
3. 检查 TIM 和 GPIO 是否在 CubeMX 中配置
4. 检查 PWM 值是否在有效范围内

问题：速度不稳定
--------------------------------------------------------------------------------
1. 增大 Kp (比例系数)
2. 适当增加 Ki (积分系数)
3. 检查编码器连接是否可靠
4. 检查电源电压是否稳定

问题：编译错误
--------------------------------------------------------------------------------
1. 确保所有头文件路径已添加
2. 确保 motor_*.c 文件已添加到工程
3. 检查 HAL 库版本兼容性

问题：控制频率不稳定
--------------------------------------------------------------------------------
1. 确保使用 vTaskDelayUntil() 而不是 vTaskDelay()
2. 检查任务优先级是否足够高
3. 检查堆栈大小是否足够 (建议 >= 1024 字节)

================================================================================
                    全局变量 (可直接使用)
================================================================================

// 电机驱动对象指针
extern Motor_Driver_TypeDef *g_pLeftMotor;
extern Motor_Driver_TypeDef *g_pRightMotor;

// 电机控制对象指针
extern Motor_Control_TypeDef *g_pLeftMotorControl;
extern Motor_Control_TypeDef *g_pRightMotorControl;

================================================================================
                    数据类型
================================================================================

// 电机通道
typedef enum {
    MOTOR_CHANNEL_LEFT = 0,
    MOTOR_CHANNEL_RIGHT
} Motor_Channel_TypeDef;

// 电机状态
typedef enum {
    MOTOR_STATE_STOPPED = 0,
    MOTOR_STATE_FORWARD,
    MOTOR_STATE_BACKWARD,
    MOTOR_STATE_BRAKE,
    MOTOR_STATE_FAULT
} Motor_State_TypeDef;

// 控制模式
typedef enum {
    MOTOR_CONTROL_MODE_OPENLOOP = 0,
    MOTOR_CONTROL_MODE_SPEED,
    MOTOR_CONTROL_MODE_POSITION
} Motor_ControlMode_TypeDef;

================================================================================
*/

#endif /* __MOTOR_QUICK_REFERENCE_H */
