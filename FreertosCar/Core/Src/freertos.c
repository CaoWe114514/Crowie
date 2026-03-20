/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "usart.h"
#include "tim.h"
#include "pid.h"
#include "motor_control.h"
#include "motor_driver.h"
#include <stdio.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* 电机控制对象 */
Motor_Control_TypeDef g_MotorLeft;
Motor_Control_TypeDef g_MotorRight;

/* 串口接收缓冲 */
uint8_t rx_byte_buffer;

/* USER CODE END Variables */
/* Definitions for MotorTask */
osThreadId_t MotorTaskHandle;
const osThreadAttr_t MotorTask_attributes = {
  .name = "MotorTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for CommTask */
osThreadId_t CommTaskHandle;
const osThreadAttr_t CommTask_attributes = {
  .name = "CommTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for uart_rx_queue */
osMessageQueueId_t uart_rx_queueHandle;
const osMessageQueueAttr_t uart_rx_queue_attributes = {
  .name = "uart_rx_queue"
};
/* Definitions for motion_cmd_queue */
osMessageQueueId_t motion_cmd_queueHandle;
const osMessageQueueAttr_t motion_cmd_queue_attributes = {
  .name = "motion_cmd_queue"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void MotorFunc(void *argument);
void CommFunc(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */
  
  /* 初始化电机控制系统 */
  Motor_ControlInit(&g_MotorLeft, MOTOR_CHANNEL_LEFT);
  Motor_ControlInit(&g_MotorRight, MOTOR_CHANNEL_RIGHT);
  
  /* 设置 PID 参数 (可根据实际调试调整) */
  Motor_ControlSetPID(&g_MotorLeft, 2.0f, 0.1f, 0.05f);
  Motor_ControlSetPID(&g_MotorRight, 2.0f, 0.1f, 0.05f);
  
  /* 使能电机控制 */
  Motor_ControlEnable(&g_MotorLeft);
  Motor_ControlEnable(&g_MotorRight);

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of uart_rx_queue */
  uart_rx_queueHandle = osMessageQueueNew (128, sizeof(uint8_t), &uart_rx_queue_attributes);

  /* creation of motion_cmd_queue */
  motion_cmd_queueHandle = osMessageQueueNew (1, sizeof(uint32_t), &motion_cmd_queue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of MotorTask */
  MotorTaskHandle = osThreadNew(MotorFunc, NULL, &MotorTask_attributes);

  /* creation of CommTask */
  CommTaskHandle = osThreadNew(CommFunc, NULL, &CommTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_MotorFunc */
/**
  * @brief  Function implementing the MotorTask thread.
  * @param  argument: Not used
  * @retval None
  */

/**
* @brief 简单的电机硬件控制函数
*/
void Motor_SetOutput(int16_t pwm_left, int16_t pwm_right)
{
  // --- 左轮控制 ---
  if (pwm_left > 0) {
    HAL_GPIO_WritePin(AIN1_GPIO_Port, AIN1_Pin, GPIO_PIN_SET);   // AIN1=1
    HAL_GPIO_WritePin(AIN2_GPIO_Port, AIN2_Pin, GPIO_PIN_RESET); // AIN2=0
  } else if (pwm_left < 0) {
    HAL_GPIO_WritePin(AIN1_GPIO_Port, AIN1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(AIN2_GPIO_Port, AIN2_Pin, GPIO_PIN_SET);
    pwm_left = -pwm_left; // 取绝对值用于PWM
  } else {
    HAL_GPIO_WritePin(AIN1_GPIO_Port, AIN1_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(AIN2_GPIO_Port, AIN2_Pin, GPIO_PIN_SET);   // 刹车
  }
  __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_3, (uint16_t)pwm_left); // 假设CH3左

  // --- 右轮控制 ---
  if (pwm_right < 0) {
    HAL_GPIO_WritePin(BIN1_GPIO_Port, BIN1_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(BIN2_GPIO_Port, BIN2_Pin, GPIO_PIN_RESET);
  } else if (pwm_right > 0) {
    HAL_GPIO_WritePin(BIN1_GPIO_Port, BIN1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BIN2_GPIO_Port, BIN2_Pin, GPIO_PIN_SET);
    pwm_right = -pwm_right;
  } else {
    HAL_GPIO_WritePin(BIN1_GPIO_Port, BIN1_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(BIN2_GPIO_Port, BIN2_Pin, GPIO_PIN_SET);
  }
  __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_4, (uint16_t)pwm_right); // 假设CH4右
}

/* USER CODE END Header_MotorFunc */
void MotorFunc(void *argument)
{
  /* USER CODE BEGIN MotorFunc */
  // 1. 初始化 PID
  PID_Init(&leftMotorPID,  2.0f, 0.1f, 0.0f, 999.0f, 500.0f);
  PID_Init(&rightMotorPID, 2.0f, 0.1f, 0.0f, 999.0f, 500.0f);

  // 2. 开启外设 (编码器 & PWM)
  HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
  HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
  HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_3);
  HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_4);

  int16_t target_L = 0;
  int16_t target_R = 0;
  uint32_t queue_msg;

  TickType_t xLastWakeTime;
  const TickType_t xFrequency = pdMS_TO_TICKS(10); // 10ms (100Hz)
  xLastWakeTime = xTaskGetTickCount();

  for(;;)
  {
    // A. 检查是否有新指令 (非阻塞接收，有就更新，没有就保持)
//    if (osMessageQueueGet(motion_cmd_queueHandle, &queue_msg, NULL, 0) == osOK) {
//      // 解包: 高16位是左轮，低16位是右轮
//      target_L = (int16_t)(queue_msg >> 16);
//      target_R = (int16_t)(queue_msg & 0xFFFF);

//      PID_SetTarget(&leftMotorPID, (float)target_L);
//      PID_SetTarget(&rightMotorPID, (float)target_R);
//    }
		
		target_L = -600;
    target_R = -600;
		
		PID_SetTarget(&leftMotorPID, (float)target_L);
    PID_SetTarget(&rightMotorPID, (float)target_R);

    // B. 读取编码器 (CNT 是 uint16，直接强转 int16 即可得到正确的差值，利用补码特性)
    int16_t speed_L = (int16_t)__HAL_TIM_GET_COUNTER(&htim1);
    int16_t speed_R = (int16_t)__HAL_TIM_GET_COUNTER(&htim2);

    // 清零计数器，准备下一次测量 (M法测速)
    __HAL_TIM_SET_COUNTER(&htim1, 0);
    __HAL_TIM_SET_COUNTER(&htim2, 0);

    // C. PID 计算
    float out_L = PID_Compute(&leftMotorPID, (float)speed_L);
    float out_R = PID_Compute(&rightMotorPID, (float)speed_R);

    // D. 执行电机输出
    Motor_SetOutput((int16_t)out_L, (int16_t)out_R);

    // E. 绝对延时 (保证 100Hz 稳定频率)
    vTaskDelayUntil(&xLastWakeTime, xFrequency);
  }
  /* USER CODE END MotorFunc */
}

/* USER CODE BEGIN Header_CommFunc */
/**
* @brief Function implementing the CommTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_CommFunc */
void CommFunc(void *argument)
{
  /* USER CODE BEGIN CommFunc */
  uint8_t rx_data;
  uint8_t state = 0; // 0:找头, 1:CMD, 2:Data...
  uint8_t buffer[5]; // 存 CMD + 4字节数据
  uint8_t buf_idx = 0;

  for(;;)
  {
    // 阻塞等待串口数据 (timeout = osWaitForever)
    if (osMessageQueueGet(uart_rx_queueHandle, &rx_data, NULL, osWaitForever) == osOK)
    {
      switch (state)
      {
        case 0: // 寻找帧头 0xAA
          if (rx_data == 0xAA) {
            state = 1;
            buf_idx = 0;
          }
          break;

        case 1: // 接收数据体 (CMD + 2字节左 + 2字节右 = 5字节)
          buffer[buf_idx++] = rx_data;
          if (buf_idx >= 5) {
            state = 2; // 接收完数据，去校验
          }
          break;

        case 2: // 校验位 (简单累加校验：CMD+Data = Checksum)
        {
          uint8_t checksum = rx_data;
          uint8_t calc_sum = 0;
          for(int i=0; i<5; i++) calc_sum += buffer[i];

          if (calc_sum == checksum)
          {
            // 校验成功，解析命令
            if (buffer[0] == 0x01) // 0x01 为速度控制指令
            {
              int16_t v_l = (int16_t)((buffer[1] << 8) | buffer[2]);
              int16_t v_r = (int16_t)((buffer[3] << 8) | buffer[4]);

              // 打包发送给 MotorTask
              uint32_t msg = ((uint16_t)v_l << 16) | (uint16_t)v_r;
              osMessageQueuePut(motion_cmd_queueHandle, &msg, 0, 0);
            }
          }
          state = 0; // 回到初始状态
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

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART2)
  {
    // 将接收到的这一个字节放入队列 (From ISR)
    osMessageQueuePut(uart_rx_queueHandle, &rx_byte_buffer, 0, 0);

    // 重新开启接收中断 (接收下一个字节)
    HAL_UART_Receive_IT(&huart2, &rx_byte_buffer, 1);
  }
}

/* USER CODE END Application */

