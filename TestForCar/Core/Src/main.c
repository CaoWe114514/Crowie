/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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

/**
  *TIM1 TIM2用于编码器
  *TIM3     用于 0.1s中断的溢出定时器
  *TIM4     用于产生pwm
  *AIN2 --> B3
  *AIN1 --> B4
  *BIN1 --> B5
  *BIN2 --> B6
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include <stdio.h>
#include "pid.h"
#include "motor.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define LENGTH 64

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

uint8_t Key_State = 0;

int16_t Speed_Left = 0;
int16_t Speed_Right = 0;

uint8_t RxBuff[LENGTH];

PID_TypeDef leftMotor;
PID_TypeDef rightMotor;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_TIM4_Init();
  MX_USART2_UART_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */

  HAL_TIM_Encoder_Start(&htim1,TIM_CHANNEL_ALL);
  HAL_TIM_Encoder_Start(&htim2,TIM_CHANNEL_ALL);

  HAL_TIM_PWM_Start(&htim4,TIM_CHANNEL_3);
  HAL_TIM_PWM_Start(&htim4,TIM_CHANNEL_4);

  HAL_TIM_Base_Start_IT(&htim3);

  HAL_UARTEx_ReceiveToIdle_IT(&huart2 ,RxBuff ,LENGTH);

  PID_Init(&leftMotor, 2.0f, 0.1f, 0.05f, 1000.0f, 500.0f);
  PID_Init(&rightMotor, 2.0f, 0.1f, 0.05f, 1000.0f, 500.0f);

  printf("Ready!\r\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

    switch (Key_State) {
      case 0:
        Left_Stop_pinState();
        Right_Stop_pinState();
        __HAL_TIM_SET_COMPARE(&htim4,TIM_CHANNEL_3,0);
        __HAL_TIM_SET_COMPARE(&htim4,TIM_CHANNEL_4,0);
        break;

      case 1:
        Left_Forward_pinState();
        Right_Forward_pinState();
        __HAL_TIM_SET_COMPARE(&htim4,TIM_CHANNEL_3,500);
        __HAL_TIM_SET_COMPARE(&htim4,TIM_CHANNEL_4,500);
        break;

      case 2:
        Left_Backward_pinState();
        Right_Backward_pinState();
        __HAL_TIM_SET_COMPARE(&htim4,TIM_CHANNEL_3,500);
        __HAL_TIM_SET_COMPARE(&htim4,TIM_CHANNEL_4,500);
        break;

      default:
        break;
    }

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

int fputc(int ch, FILE *f)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, 1);
  return ch;
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
  if (huart->Instance == USART2)
  {
    HAL_UARTEx_ReceiveToIdle_IT(&huart2 ,RxBuff ,LENGTH);
  }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  int16_t Encoder_Left = 0;
  int16_t Encoder_Right = 0;
  if (htim->Instance == TIM3)
  {
    Encoder_Left = __HAL_TIM_GET_COUNTER(&htim1);
    Encoder_Right = __HAL_TIM_GET_COUNTER(&htim2);
    Speed_Left = Encoder_Left;
    Speed_Right = Encoder_Right;

    __HAL_TIM_SET_COUNTER(&htim1,0);
    __HAL_TIM_SET_COUNTER(&htim2,0);

    printf("Speed_Left:%d Speed_Right:%d\r\n",Speed_Left,Speed_Right);
  }
}

// 定义一个全局变量记录上一次触发时间
volatile uint32_t last_interrupt_time = 0;

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == K1_Pin)
  {
    uint32_t current_time = HAL_GetTick();

    if (current_time - last_interrupt_time > 80)
    {
      Key_State = 0;
      last_interrupt_time = current_time;
      printf("Key_State = 0\r\n");
    }
  }

  if (GPIO_Pin == K2_Pin)
  {
    uint32_t current_time = HAL_GetTick();
    if (current_time - last_interrupt_time > 80)
    {
      Key_State = 1;
      last_interrupt_time = current_time;
      printf("Key_State = 1\r\n");
    }
  }

  if (GPIO_Pin == K3_Pin)
  {
    uint32_t current_time = HAL_GetTick();
    if (current_time - last_interrupt_time > 80)
    {
      Key_State = 2;
      last_interrupt_time = current_time;
      printf("Key_State = 2\r\n");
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
