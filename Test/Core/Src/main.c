/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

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

/* USER CODE BEGIN PV */
/* USER CODE BEGIN PV */
// 宏定义
#define K1_Pin GPIO_PIN_0
#define K1_GPIO_Port GPIOA
#define L_R_Pin GPIO_PIN_1
#define L_R_GPIO_Port GPIOA
#define L_G_Pin GPIO_PIN_2
#define L_G_GPIO_Port GPIOA
#define L_B_Pin GPIO_PIN_3
#define L_B_GPIO_Port GPIOA

// 全局变量
volatile uint8_t start_flag = 0;           // 启动标志
volatile uint32_t timer_counter = 0;       // 定时器计数器
volatile uint32_t start_time = 0;          // 开始时间
volatile uint32_t end_time = 0;            // 结束时间
volatile uint8_t breath_count = 0;         // 呼吸灯计数
volatile uint8_t flow_count = 0;           // 流水灯计数
volatile uint8_t cycle_count = 0;          // 循环计数
volatile uint8_t led_state = 0;            // LED状态
volatile uint16_t pwm_value = 0;           // PWM值
volatile uint8_t breath_direction = 1;     // 呼吸方向
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* USER CODE BEGIN 0 */
#include <stdio.h>

// 重定向printf到串口
int _write(int file, char *ptr, int len)
{
  HAL_UART_Transmit(&huart1, (uint8_t*)ptr, len, HAL_MAX_DELAY);
  return len;
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART1_UART_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
// 启动PWM输出用于呼吸灯
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);  // 红灯
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);  // 绿灯
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);  // 蓝灯

  // 初始关闭所有LED
  HAL_GPIO_WritePin(L_R_GPIO_Port, L_R_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(L_G_GPIO_Port, L_G_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(L_B_GPIO_Port, L_B_Pin, GPIO_PIN_RESET);

  printf("系统就绪，等待按键启动...\r\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
/* USER CODE BEGIN 4 */
// PA0外部中断回调函数
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == K1_Pin)
  {
    if (start_flag == 0)
    {
      start_flag = 1;
      start_time = HAL_GetTick();  // 记录开始时间

      // 串口发送启动信息
      printf("彦宇师兄天下无敌\r\n");

      // 启动定时器
      HAL_TIM_Base_Start_IT(&htim2);
      timer_counter = 0;
    }
  }
}

// 定时器中断回调函数
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM2)
  {
    timer_counter++;

    // 5秒后显示考核开始
    if (start_flag == 1 && timer_counter == 5000)  // 5000ms = 5s
    {
      printf("考核开始！！！\r\n");
      start_flag = 2;
      cycle_count = 0;
      breath_count = 0;
      flow_count = 0;
    }

    // 呼吸灯效果
    if (start_flag == 2 && breath_count < 2)
    {
      // 呼吸灯控制 (每10ms调整一次PWM)
      if (timer_counter % 10 == 0)
      {
        if (breath_direction)
        {
          pwm_value += 10;
          if (pwm_value >= 1000)
          {
            breath_direction = 0;
          }
        }
        else
        {
          pwm_value -= 10;
          if (pwm_value <= 0)
          {
            breath_direction = 1;
            breath_count++;
          }
        }

        // 设置RGB呼吸灯
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, pwm_value);  // 红灯
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, pwm_value);  // 绿灯
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, pwm_value);  // 蓝灯
      }
    }

    // 流水灯效果 (每秒切换一次)
    if (start_flag == 2 && breath_count >= 2 && timer_counter % 1000 == 0)
    {
      flow_count++;

      // 关闭所有LED
      HAL_GPIO_WritePin(L_R_GPIO_Port, L_R_Pin, GPIO_PIN_RESET);
      HAL_GPIO_WritePin(L_G_GPIO_Port, L_G_Pin, GPIO_PIN_RESET);
      HAL_GPIO_WritePin(L_B_GPIO_Port, L_B_Pin, GPIO_PIN_RESET);

      // 流水灯序列
      switch (flow_count % 3)
      {
        case 0:
          HAL_GPIO_WritePin(L_R_GPIO_Port, L_R_Pin, GPIO_PIN_SET);
          break;
        case 1:
          HAL_GPIO_WritePin(L_G_GPIO_Port, L_G_Pin, GPIO_PIN_SET);
          break;
        case 2:
          HAL_GPIO_WritePin(L_B_GPIO_Port, L_B_Pin, GPIO_PIN_SET);
          break;
      }

      // 完成一次流水灯循环
      if (flow_count == 3)
      {
        flow_count = 0;
        breath_count = 0;
        cycle_count++;

        // 完成5次循环后显示时间
        if (cycle_count >= 5)
        {
          end_time = HAL_GetTick();
          uint32_t total_time = end_time - start_time;
          printf("总耗时: %lu ms\r\n", total_time);

          // 重置状态
          start_flag = 0;
          HAL_TIM_Base_Stop_IT(&htim2);

          // 关闭所有LED
          HAL_GPIO_WritePin(L_R_GPIO_Port, L_R_Pin, GPIO_PIN_RESET);
          HAL_GPIO_WritePin(L_G_GPIO_Port, L_G_Pin, GPIO_PIN_RESET);
          HAL_GPIO_WritePin(L_B_GPIO_Port, L_B_Pin, GPIO_PIN_RESET);
        }
      }
    }
  }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
