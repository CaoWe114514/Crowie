/**
  ******************************************************************************
  * @file           : motor_driver_readme.md
  * @brief          : Motor driver module documentation
  *                   电机驱动模块使用说明
  ******************************************************************************
  */

# 电机驱动模块使用说明

## 模块结构

```
Core/
├── Inc/
│   ├── motor_config.h      # 硬件配置参数 (移植时需修改)
│   ├── motor_driver.h      # 驱动层接口 (硬件抽象层)
│   └── motor_control.h     # 控制层接口 (PID 闭环控制)
└── Src/
    ├── motor_driver.c      # 驱动层实现
    ├── motor_control.c     # 控制层实现
    └── motor_usage_example.c  # 使用示例
```

## 快速开始

### 1. 配置硬件参数

修改 `motor_config.h` 中的硬件配置：

```c
/* 左轮电机配置 */
#define MOTOR_LEFT_PWM_TIM          (&htim4)
#define MOTOR_LEFT_PWM_CHANNEL      TIM_CHANNEL_3
#define MOTOR_LEFT_DIR_PORT1        AIN1_GPIO_Port
#define MOTOR_LEFT_DIR_PIN1         AIN1_Pin
#define MOTOR_LEFT_ENCODER_TIM      (&htim1)

/* 右轮电机配置 */
#define MOTOR_RIGHT_PWM_TIM         (&htim4)
#define MOTOR_RIGHT_PWM_CHANNEL     TIM_CHANNEL_4
// ... 其他配置
```

### 2. 初始化电机

在 `MX_FREERTOS_Init()` 中添加：

```c
void MX_FREERTOS_Init(void) {
    /* ... 其他初始化代码 ... */

    /* 初始化电机控制 */
    Motor_AppInit();

    /* 创建电机控制任务 */
    Motor_CreateTasks();
}
```

### 3. 控制电机速度

```c
/* 设置目标速度 */
Motor_SetTargetSpeed(500.0f, 500.0f);  // 左右轮都以 500 的速度前进

/* 停止 */
Motor_StopAll();

/* 原地旋转 */
Motor_SetTargetSpeed(300.0f, -300.0f);
```

## 移植指南

### 移植到新项目

1. **复制文件**
   - 将 `motor_config.h`, `motor_driver.h`, `motor_control.h` 复制到 `Core/Inc/`
   - 将 `motor_driver.c`, `motor_control.c` 复制到 `Core/Src/`

2. **修改硬件配置**
   - 编辑 `motor_config.h` 中的定时器、GPIO 配置

3. **添加文件到工程**
   - 在 IDE 中将新文件添加到工程

4. **初始化调用**
   - 在 FreeRTOS 初始化中添加 `Motor_AppInit()` 和 `Motor_CreateTasks()`

### 适配不同硬件

#### 更改 PWM 定时器
```c
#define MOTOR_LEFT_PWM_TIM          (&htim2)  // 改为 TIM2
#define MOTOR_LEFT_PWM_CHANNEL      TIM_CHANNEL_1  // 改为 CH1
```

#### 更改编码器定时器
```c
#define MOTOR_LEFT_ENCODER_TIM      (&htim3)  // 改为 TIM3
```

#### 更改方向引脚
```c
#define MOTOR_LEFT_DIR_PORT1        GPIOC
#define MOTOR_LEFT_DIR_PIN1         GPIO_PIN_1
```

## API 参考

### 驱动层 API (motor_driver.h)

```c
/* 初始化 */
HAL_StatusTypeDef Motor_DriverInit(Motor_Driver_TypeDef *motor, Motor_Channel_TypeDef channel);

/* 设置 PWM */
HAL_StatusTypeDef Motor_SetPWM(Motor_Driver_TypeDef *motor, int16_t pwm);

/* 获取编码器 */
int16_t Motor_GetEncoderCount(Motor_Driver_TypeDef *motor);

/* 停止/刹车 */
HAL_StatusTypeDef Motor_Stop(Motor_Driver_TypeDef *motor);
HAL_StatusTypeDef Motor_Brake(Motor_Driver_TypeDef *motor);
```

### 控制层 API (motor_control.h)

```c
/* 初始化 */
HAL_StatusTypeDef Motor_ControlInit(Motor_Control_TypeDef *motor, Motor_Channel_TypeDef channel);

/* 设置速度 */
HAL_StatusTypeDef Motor_ControlSetSpeed(Motor_Control_TypeDef *motor, float speed);

/* 控制循环 */
HAL_StatusTypeDef Motor_ControlLoop(Motor_Control_TypeDef *motor);

/* PID 参数调整 */
void Motor_ControlSetPID(Motor_Control_TypeDef *motor, float kp, float ki, float kd);
```

### 应用层 API (motor_usage_example.c)

```c
/* 初始化 */
void Motor_AppInit(void);

/* 创建任务 */
void Motor_CreateTasks(void);

/* 速度控制 */
void Motor_SetTargetSpeed(float speed_left, float speed_right);
void Motor_StopAll(void);
void Motor_EnableAll(void);
void Motor_DisableAll(void);
```

## 配置选项

### 控制周期
```c
#define MOTOR_CONTROL_PERIOD_MS     (10U)       // 10ms = 100Hz
```

### PID 参数
```c
#define MOTOR_PID_KP_DEFAULT        (2.0f)
#define MOTOR_PID_KI_DEFAULT        (0.1f)
#define MOTOR_PID_KD_DEFAULT        (0.0f)
```

### 死区补偿
```c
#define MOTOR_DEADZONE_COMPENSATION_ENABLE  (1U)  // 启用
#define MOTOR_DEADZONE_VALUE        (10U)       // 死区值
```

### 调试输出
```c
#define MOTOR_DEBUG_ENABLE          (1U)        // 启用调试
#define MOTOR_DEBUG_PRINTF          printf      // 输出函数
```

## 注意事项

1. **定时器配置**: 确保 PWM 定时器和编码器定时器在 CubeMX 中已正确配置
2. **中断优先级**: FreeRTOS 环境下，确保 HAL 中断优先级配置正确
3. **堆栈大小**: 电机控制任务建议至少 1024 字节堆栈
4. **控制频率**: 修改 `MOTOR_CONTROL_PERIOD_MS` 时需同步调整任务延时
5. **PID 调参**: 建议先使用较小的 Kp，逐步增加直到响应满意

## 故障排除

### 电机不转
- 检查 PWM 定时器是否启动
- 检查方向引脚配置是否正确
- 检查使能信号是否有效

### 速度不稳定
- 调整 PID 参数 (增大 Kp 或 Ki)
- 检查编码器连接是否可靠
- 检查电源电压是否稳定

### 编译错误
- 确保所有头文件路径已添加到包含路径
- 检查 HAL 库版本兼容性
- 确保 FreeRTOS 已正确配置

## 版本历史

- v1.0.0 - 初始版本
  - 硬件抽象层
  - PID 闭环控制
  - FreeRTOS 集成
  - 高可移植性设计
