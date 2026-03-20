/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "pid.h" 
#include "tim.h"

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

int16_t err_x = 0; 
int16_t err_y = 0;


uint8_t Posi_Buffer[5]; 


extern uint8_t rx_byte_temp; 

PID_Config pid_yaw;
PID_Config pid_pitch;

/* USER CODE END Variables */
/* Definitions for StartParse */
osThreadId_t StartParseHandle;
const osThreadAttr_t StartParse_attributes = {
  .name = "StartParse",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for StartControl */
osThreadId_t StartControlHandle;
const osThreadAttr_t StartControl_attributes = {
  .name = "StartControl",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for UartDataQueue */
osMessageQueueId_t UartDataQueueHandle;
const osMessageQueueAttr_t UartDataQueue_attributes = {
  .name = "UartDataQueue"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

void Set_Servo_Yaw_Speed(int16_t speed_offset) {
    int32_t pulse = 1500 - speed_offset; 
    if(pulse > 2500) pulse = 2500;
    if(pulse < 500) pulse = 500;
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, pulse);
}

void Set_Servo_Pitch_Speed(int16_t speed_offset) {
    int32_t pulse = 1500 - speed_offset;
    if(pulse > 2500) pulse = 2500;
    if(pulse < 500) pulse = 500;
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, pulse);
}

void Process_Byte(uint8_t data)
{
    static int state = 0; // 简单状态机
    static uint8_t data_cnt = 0;

    switch (state) {
        case 0: if (data == 0xAA) state = 1; break; // Header 1
        case 1: 
            if (data == 0x55) { state = 2; data_cnt = 0; } // Header 2
            else state = 0; 
            break;
        case 2: // Data
            Posi_Buffer[data_cnt++] = data;
            if (data_cnt >= 5) {
                // 校验
                uint8_t received_sum = Posi_Buffer[4];
                uint16_t sum = 0xAA + 0x55 + Posi_Buffer[0] + Posi_Buffer[1] + Posi_Buffer[2] + Posi_Buffer[3];
                if ((sum & 0xFF) == received_sum) {
                    taskENTER_CRITICAL();
                    err_x = (int16_t)((Posi_Buffer[1] << 8) | Posi_Buffer[0]);
                    err_y = (int16_t)((Posi_Buffer[3] << 8) | Posi_Buffer[2]);
                    taskEXIT_CRITICAL();
                }
                state = 0;
            }
            break;
    }
}

/* USER CODE END FunctionPrototypes */

void StartParseTask(void *argument);
void StartControlTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */
	
	PID_Init(&pid_yaw,   0.6f, 0.0f, 2.0f, 500.0f);
  PID_Init(&pid_pitch, 1.0f, 0.0f, 2.0f, 500.0f);
	
	HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);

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
  /* creation of UartDataQueue */
  UartDataQueueHandle = osMessageQueueNew (128, sizeof(uint8_t), &UartDataQueue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of StartParse */
  StartParseHandle = osThreadNew(StartParseTask, NULL, &StartParse_attributes);

  /* creation of StartControl */
  StartControlHandle = osThreadNew(StartControlTask, NULL, &StartControl_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartParseTask */
/**
  * @brief  Function implementing the StartParse thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartParseTask */
void StartParseTask(void *argument)
{
  /* USER CODE BEGIN StartParseTask */
	
	uint8_t byte_received;
  osStatus_t status;
  
	/* Infinite loop */
  for(;;)
  {
		
		status = osMessageQueueGet(UartDataQueueHandle, &byte_received, NULL, osWaitForever);
		
		if (status == osOK) {
        Process_Byte(byte_received);
    }

  }
  /* USER CODE END StartParseTask */
}

/* USER CODE BEGIN Header_StartControlTask */
/**
* @brief Function implementing the StartControl thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartControlTask */
void StartControlTask(void *argument)
{
  /* USER CODE BEGIN StartControlTask */
	
	int16_t local_err_x, local_err_y;
  int16_t out_yaw, out_pitch;
	
  /* Infinite loop */
  for(;;)
  {
		
		taskENTER_CRITICAL();
    local_err_x = err_x;
    local_err_y = err_y;
    taskEXIT_CRITICAL();

   
    out_yaw   = PID_Calculate(&pid_yaw,   local_err_x);
    out_pitch = PID_Calculate(&pid_pitch, local_err_y);
		

   
    Set_Servo_Yaw_Speed(out_yaw);
    Set_Servo_Pitch_Speed(out_pitch);

    osDelay(20);
  }
  /* USER CODE END StartControlTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

