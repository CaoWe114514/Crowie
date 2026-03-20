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

#include <stdio.h>
#include "tim.h"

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

uint16_t hungry = 600;
uint16_t thirsty = 600;
uint16_t mood = 600;

uint8_t is_hungry = 0; //标志是否饿肚子
uint8_t is_thirsty = 0;
uint8_t is_mood = 0;
uint8_t is_dizzy = 0;
uint8_t is_live = 0;

uint8_t last_dizzy = 0;
uint8_t current_dizzy = 0;

uint8_t hungry_cut = 0; // 饿肚子发送计数
uint8_t cut = 0;
uint8_t dizzy_cut = 0;

uint8_t dead_flag = 0;


/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void ValuePeriod();
void dead();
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
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */

  HAL_TIM_Base_Start_IT(&htim2);
  HAL_TIM_Base_Start_IT(&htim3);

  HAL_GPIO_WritePin(GPIOC,L1_Pin,GPIO_PIN_RESET);
  printf("哈基鼠起床了！\r\n");

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    if (dizzy_cut >= 5 && dead_flag == 0) {
      is_live = 1;
    }

    if (is_live == 1 && dead_flag == 0) {
      dead();
      dead_flag = 1;
    }

    ValuePeriod();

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

int fputc(int ch , FILE *f) {
  HAL_UART_Transmit(&huart1, (uint8_t*)&ch , 1 ,1);
  return ch;
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef* htim) {

  if (htim -> Instance == TIM2 && is_live == 0) { // 每毫秒中断一次

    cut++;
    hungry--;
    thirsty--;
    if (hungry >= 600) {
      is_hungry = 0;
    }
    if (hungry >= 400 && hungry < 600) {
      is_hungry = 1;
      is_dizzy = 0;
    }
    if (hungry < 400 && hungry >= 200) {
      is_hungry = 2;
      is_dizzy = 0;
    }    if (hungry < 200 && hungry > 0) {
      is_dizzy = 1;
    }

    if (thirsty > 600) {
      is_thirsty = 0;
    }
    if (thirsty < 600 && thirsty >= 400) {
      is_thirsty = 1;
    }
    if (thirsty < 400 && thirsty > 0) {
      is_thirsty = 2;
    }

    if (is_hungry == 2) {
      mood--;
    }
    if (is_thirsty == 2) {
      mood--;
    }

    if (cut >= 5) {
      printf("Hungry = %.1f,Thirsty = %.1f,Mood = %.1f\r\n",hungry/10.0,thirsty/10.0,mood/10.0);
      cut = 0;
    }

    if (is_dizzy) {
      last_dizzy = 1;
    }

    if (!is_dizzy) {
      last_dizzy = 0;
      dizzy_cut = 0;
    }

  }

  if (htim -> Instance == TIM3 && is_live == 0) { // 每秒中断一次
    hungry_cut++;
    if (hungry_cut >= 2) {

      if (is_hungry == 1) {
        printf("哈基鼠饿肚子!\r\n");
        hungry_cut = 0;
      }

    }

    if (hungry_cut >= 1) {

      if (is_hungry == 2) {
        printf("哈基鼠饿肚子，不开心!\r\n");
      }

    }

    if (is_dizzy == 1 && last_dizzy == 1) {
      dizzy_cut++;
    }

  }

}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
  static uint32_t t1 = 0;
  uint32_t t2 = HAL_GetTick();

  if (GPIO_Pin == K1_Pin) {
    if (t2 - t1 > 20) {
      if (HAL_GPIO_ReadPin(GPIOB,K1_Pin) == GPIO_PIN_SET && mood + 50 <= 1000) {
        if (mood <= 800 && is_hungry != 2) {
          mood+=50;
          printf("抚摸成功!\r\n");
        }
      }
    }
    t1 = t2;
  }

  if (GPIO_Pin == K2_Pin) {
    if (t2 - t1 > 20) {
      if (HAL_GPIO_ReadPin(GPIOB,K2_Pin) == GPIO_PIN_SET && mood - 200 >= 10) {
        mood-=200;
        if (is_dizzy) {
          is_dizzy = 0;
        }
        printf("殴打成功！\r\n");
      }
    }
    t1 = t2;
  }

}

void ValuePeriod() {
  if (hungry <= 20) {
    hungry = 0;

  }

  if (thirsty <= 20) {
    thirsty = 0;
  }

  if (mood <= 20) {
    mood = 0;
    is_live = 1;
  }

  if (hungry >= 1000) {
    hungry = 1000;
  }

  if (thirsty >= 1000) {
    thirsty = 1000;
  }

  if (mood >= 1000) {
    mood = 1000;
  }

}

void dead() {
    printf("鼠鼠我的命好苦！");
    HAL_GPIO_WritePin(GPIOC,L1_Pin,GPIO_PIN_SET);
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
