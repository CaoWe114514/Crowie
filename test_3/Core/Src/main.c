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

#include <stdio.h>

#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "simple_pid.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define LENGTH  64

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
float v = 0;
uint8_t BUF[64] = "Ready\r\n";

extern int32_t e_ang;

// float currentSpeed = 0;

SimplePID motor_pid;

// uint8_t vv[50];

uint8_t RxBuff[LENGTH];

volatile uint8_t uart_data_ready = 0;
// float target_speed = -114.0f;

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
  MX_USART1_UART_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */

  HAL_TIM_PWM_Start(&htim1,TIM_CHANNEL_1);
  HAL_TIM_Encoder_Start(&htim3,TIM_CHANNEL_ALL);
  HAL_UART_Transmit(&huart1,BUF, 64, 1000);

  HAL_GPIO_WritePin(GPIOA,IN1_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOA,IN2_Pin, GPIO_PIN_SET);

  PID_Init(&motor_pid, 18.0f, 100.0f, 0.0f, 2000.0f);

  float target_speed = -150.0f;    // 目标速度
  float current_speed = 0.0f;     // 当前速度（需要从传感器读取）

  HAL_UARTEx_ReceiveToIdle_IT(&huart1 ,RxBuff ,LENGTH);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    if (target_speed > 0) {
    HAL_GPIO_WritePin(GPIOA,IN1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA,IN2_Pin, GPIO_PIN_SET);
    }
    if (target_speed < 0) {
    HAL_GPIO_WritePin(GPIOA,IN1_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOA,IN2_Pin, GPIO_PIN_RESET);
    }
    // HAL_GPIO_WritePin(GPIOA,IN1_Pin, GPIO_PIN_RESET);
    // HAL_GPIO_WritePin(GPIOA,IN2_Pin, GPIO_PIN_SET);

    current_speed = (float)e_ang / 1.04f;

    printf("Target: %.1f, Current: %.1f, Error: %.1f,v = %.1f,e_ang = %d \r\n",target_speed, current_speed, target_speed - current_speed,v,e_ang);

    // sscanf((char *)RxBuff,"%f",&target_speed);

    // if (uart_data_ready) {
    //   uart_data_ready = 0;
    //   // 使用 sscanf 从缓冲区解析
    //   if (sscanf((char *)RxBuff, "%f", &target_speed) == 1) {
    //     printf("New target speed: %.1f\r\n", target_speed);
    //   }
    // }

    if (uart_data_ready) {
      uart_data_ready = 0;

      // 清理数据：移除可能的换行符、回车符
      for(int i = 0; i < LENGTH && RxBuff[i] != '\0'; i++) {
        if(RxBuff[i] == '\r' || RxBuff[i] == '\n') {
          RxBuff[i] = '\0';
          break;
        }
      }

      float new_speed;
      if (sscanf((char *)RxBuff, "%f", &new_speed) == 1) {
        target_speed = new_speed;
        printf("New target speed set to: %.1f\r\n", target_speed);
      } else {
        printf("Error: Invalid input format.\r\n");
      }

      HAL_UARTEx_ReceiveToIdle_IT(&huart1, RxBuff, LENGTH);
    }


    v = PID_Compute(&motor_pid, target_speed, current_speed);

    __HAL_TIM_SET_COMPARE(&htim1,TIM_CHANNEL_1,(uint16_t)v);

    HAL_Delay(10);
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    if (HAL_GPIO_ReadPin(GPIOA,K1_Pin) == GPIO_PIN_SET ) {
      HAL_Delay(50);
      if (HAL_GPIO_ReadPin(GPIOA,K1_Pin) == GPIO_PIN_SET) {
        v += 1;
      }
    }

    if (HAL_GPIO_ReadPin(GPIOC,K2_Pin) == GPIO_PIN_SET ) {
      HAL_Delay(50);
      if (HAL_GPIO_ReadPin(GPIOC,K2_Pin) == GPIO_PIN_SET) {
        v -= 1;
      }
    }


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
  HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 1);
  return ch;
}

// void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
//   if (htim -> Instance == TIM3) {
//   }
// }

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
  if (huart->Instance == USART1)
  {
    // 确保字符串以空字符结尾
    if (Size < LENGTH) {
      RxBuff[Size] = '\0';
    } else {
      RxBuff[LENGTH - 1] = '\0';
    }
    uart_data_ready = 1; // 设置数据就绪标志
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
