/**
  ******************************************************************************
  * @file           : motor_integration_guide.md
  * @brief          : Guide for integrating new motor driver into existing project
  *                   电机驱动集成指南
  ******************************************************************************
  */

# 电机驱动集成指南

## 已完成的工作

我已经为你创建了完整的电机驱动模块，包含以下文件：

### 头文件 (Core/Inc/)
1. **motor_config.h** - 硬件配置参数
2. **motor_driver.h** - 驱动层接口 (硬件抽象层)
3. **motor_control.h** - 控制层接口 (PID 闭环控制)

### 源文件 (Core/Src/)
1. **motor_driver.c** - 驱动层实现
2. **motor_control.c** - 控制层实现
3. **motor_usage_example.c** - 使用示例
4. **motor_driver_readme.md** - 详细文档

## 集成步骤

### 步骤 1: 修改 freertos.c

#### 1.1 添加头文件包含

在 `freertos.c` 的 Includes 部分添加：

```c
/* USER CODE BEGIN Includes */
#include "usart.h"
#include "tim.h"
#include "pid.h"
#include "motor_control.h"    // 新增
#include "motor_driver.h"     // 新增
#include <stdio.h>
/* USER CODE END Includes */
```

#### 1.2 修改全局变量

将原来的 PID 结构体替换为电机控制对象：

```c
/* USER CODE BEGIN Variables */
/* 电机控制对象 */
Motor_Control_TypeDef g_MotorLeft;
Motor_Control_TypeDef g_MotorRight;
uint8_t rx_byte_buffer;
/* USER CODE END Variables */
```

#### 1.3 在 MX_FREERTOS_Init 中初始化

```c
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */
  
  /* 初始化电机控制系统 */
  Motor_ControlInit(&g_MotorLeft, MOTOR_CHANNEL_LEFT);
  Motor_ControlInit(&g_MotorRight, MOTOR_CHANNEL_RIGHT);
  
  /* 设置 PID 参数 */
  Motor_ControlSetPID(&g_MotorLeft, 2.0f, 0.1f, 0.05f);
  Motor_ControlSetPID(&g_MotorRight, 2.0f, 0.1f, 0.05f);
  
  /* 使能电机控制 */
  Motor_ControlEnable(&g_MotorLeft);
  Motor_ControlEnable(&g_MotorRight);
  
  /* USER CODE END Init */
  /* ... 其余代码保持不变 ... */
}
```

#### 1.4 简化 MotorFunc 任务

```c
void MotorFunc(void *argument)
{
  /* USER CODE BEGIN MotorFunc */
  
  /* 设置初始目标速度 */
  Motor_ControlSetSpeed(&g_MotorLeft, -600.0f);
  Motor_ControlSetSpeed(&g_MotorRight, -600.0f);

  TickType_t xLastWakeTime;
  const TickType_t xFrequency = pdMS_TO_TICKS(10); // 10ms
  xLastWakeTime = xTaskGetTickCount();

  for(;;)
  {
    /* 执行电机控制循环 */
    Motor_ControlLoop(&g_MotorLeft);
    Motor_ControlLoop(&g_MotorRight);

    /* 绝对延时 */
    vTaskDelayUntil(&xLastWakeTime, xFrequency);
  }
  /* USER CODE END MotorFunc */
}
```

#### 1.5 可以删除或保留的旧代码

以下旧代码现在可以删除 (因为已经封装到驱动中)：

- `Motor_SetOutput()` 函数 - 已封装到 `motor_driver.c`
- 原来的 PID 初始化代码 - 已封装到 `motor_control.c`
- 编码器读取和清零代码 - 已封装到 `Motor_GetSpeed()`

### 步骤 2: 配置硬件参数

编辑 `motor_config.h`，根据你的硬件修改以下配置：

```c
/* 左轮配置 */
#define MOTOR_LEFT_PWM_TIM          (&htim4)
#define MOTOR_LEFT_PWM_CHANNEL      TIM_CHANNEL_3
#define MOTOR_LEFT_DIR_PORT1        AIN1_GPIO_Port
#define MOTOR_LEFT_DIR_PIN1         AIN1_Pin
#define MOTOR_LEFT_DIR_PORT2        AIN2_GPIO_Port
#define MOTOR_LEFT_DIR_PIN2         AIN2_Pin
#define MOTOR_LEFT_ENCODER_TIM      (&htim1)

/* 右轮配置 */
#define MOTOR_RIGHT_PWM_TIM         (&htim4)
#define MOTOR_RIGHT_PWM_CHANNEL     TIM_CHANNEL_4
#define MOTOR_RIGHT_DIR_PORT1       BIN1_GPIO_Port
#define MOTOR_RIGHT_DIR_PIN1        BIN1_Pin
// ... 其他配置
```

### 步骤 3: 将文件添加到工程

在 STM32CubeIDE 或其他 IDE 中：

1. 右键点击项目 -> 添加文件
2. 添加以下文件到工程：
   - Core/Src/motor_driver.c
   - Core/Src/motor_control.c
   - Core/Src/motor_usage_example.c (可选，参考用)

## 使用新的电机驱动

### 基本速度控制

```c
/* 设置左右轮速度 */
Motor_ControlSetSpeed(&g_MotorLeft, 500.0f);
Motor_ControlSetSpeed(&g_MotorRight, 500.0f);

/* 停止 */
Motor_ControlStop(&g_MotorLeft);
Motor_ControlStop(&g_MotorRight);
```

### 调整 PID 参数

```c
/* 如果速度响应不理想，可以调整 PID 参数 */
Motor_ControlSetPID(&g_MotorLeft, 2.5f, 0.15f, 0.05f);
Motor_ControlSetPID(&g_MotorRight, 2.5f, 0.15f, 0.05f);
```

### 串口控制集成

修改 `CommFunc` 任务，在接收到速度命令时调用：

```c
void CommFunc(void *argument)
{
  /* USER CODE BEGIN CommFunc */
  uint8_t rx_data;
  uint8_t state = 0;
  uint8_t buffer[5];
  uint8_t buf_idx = 0;

  for(;;)
  {
    if (osMessageQueueGet(uart_rx_queueHandle, &rx_data, NULL, osWaitForever) == osOK)
    {
      switch (state)
      {
        case 0:
          if (rx_data == 0xAA) {
            state = 1;
            buf_idx = 0;
          }
          break;

        case 1:
          buffer[buf_idx++] = rx_data;
          if (buf_idx >= 5) {
            state = 2;
          }
          break;

        case 2:
        {
          uint8_t checksum = rx_data;
          uint8_t calc_sum = 0;
          for(int i=0; i<5; i++) calc_sum += buffer[i];

          if (calc_sum == checksum)
          {
            if (buffer[0] == 0x01)
            {
              int16_t v_l = (int16_t)((buffer[1] << 8) | buffer[2]);
              int16_t v_r = (int16_t)((buffer[3] << 8) | buffer[4]);

              /* 使用新的驱动 API 设置速度 */
              Motor_ControlSetSpeed(&g_MotorLeft, (float)v_l);
              Motor_ControlSetSpeed(&g_MotorRight, (float)v_r);
            }
          }
          state = 0;
        }
          break;

        default:
          state = 0;
          break;
      }
    }
  }
  /* USER CODE END CommFunc */
}
```

## 优势对比

### 原代码的问题
- ❌ 硬件代码和控制逻辑混在一起
- ❌ 难以移植到新硬件
- ❌ 重复代码多
- ❌ 缺少错误处理
- ❌ 调试困难

### 新驱动的优势
- ✅ 分层架构 (驱动层 + 控制层)
- ✅ 高可移植性 (只需修改 config 文件)
- ✅ 代码复用性强
- ✅ 完善的错误处理
- ✅ 支持调试输出
- ✅ 可配置参数丰富
- ✅ 易于扩展和维护

## 故障排除

### 编译错误 "找不到 motor_xxx.h"
- 确保头文件路径已添加到 IDE 的包含路径中

### 电机不转
- 检查 `motor_config.h` 中的硬件配置是否正确
- 检查 TIM 和 GPIO 是否在 CubeMX 中正确配置
- 检查电机是否已使能 (`Motor_ControlEnable`)

### PID 效果不好
- 调整 `motor_config.h` 中的默认 PID 参数
- 或运行时调用 `Motor_ControlSetPID()` 动态调整

## 下一步

1. 将新文件添加到你的工程
2. 修改 `motor_config.h` 适配你的硬件
3. 按照本指南修改 `freertos.c`
4. 编译并测试
5. 根据需要调整 PID 参数

如有问题，请参考 `motor_driver_readme.md` 获取详细文档。
