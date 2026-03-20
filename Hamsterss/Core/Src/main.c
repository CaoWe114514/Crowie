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
#include "colour.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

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

float hungry  = 60;
float thirsty = 60;
float mood = 60;

uint8_t is_hungry = 0;   // ??????? 60-100??0??40-60??1??20-40??2??0-20??3
uint8_t is_thirsty =  0; // ????? 60-100??0??40-60??1?? 0-40??2
uint8_t is_mood = 0;     // ?????? 60-100??0??40-60??1??20-40??2??0-20??3
uint8_t is_dizzy = 0;
uint8_t is_dead = 0;

uint32_t basic_cut = 0;
uint32_t special_cut = 0;
uint16_t dizzy_cut = 0;

uint8_t riseFlag = 0;
uint8_t checkFlag = 0;
color_t detected_color;

uint8_t s[10];
uint8_t Buffer[LENGTH];

uint8_t data_ready = 0;
uint32_t received_size = 0;

uint8_t end = 0;

// volatile uint32_t tick = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);

color_t detect_color(const uint8_t* sensor_data, uint32_t data_len);

void overflowCheck(void);
void hungryCheck(void);
void thirstyCheck(void);
void moodCheck(void);
void dizzyCheck(void);
void deadCheck(void);
void colourCheck(void);
void dead();
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
  if(huart->Instance == USART2)
  {
    HAL_UARTEx_ReceiveToIdle_IT(&huart2, Buffer, LENGTH);
  }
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
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  HAL_UARTEx_ReceiveToIdle_IT(&huart2,Buffer,LENGTH);

  HAL_TIM_Base_Start_IT(&htim2);
  HAL_TIM_Base_Start_IT(&htim3);

  HAL_GPIO_WritePin(GPIOC,L1_Pin,GPIO_PIN_RESET);
  printf("鼠鼠起床了!\r\n");

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    overflowCheck();
    hungryCheck();
    thirstyCheck();
    moodCheck();
    deadCheck();
    colourCheck();
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    dead();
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
  HAL_UART_Transmit(&huart1, (uint8_t*)&ch , 1 ,HAL_MAX_DELAY);
  return ch;
}

void basicReduce(void);

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef* htim) {
  if (htim -> Instance == TIM2) {
    basicReduce();

    basic_cut++;
    if (basic_cut >= 5) {
      printf("hungry = %.1lf,thirsty = %.1lf,mood = %.1lf\r\n",hungry,thirsty,mood);
      basic_cut = 0;
    }

  }

  if (htim -> Instance == TIM3) {
    special_cut++;
    if (is_hungry == 2) printf("鼠鼠饿肚子,不高兴!\r\n");

    if (special_cut % 2 == 0) {
      if (is_thirsty == 1) printf("鼠鼠渴渴!\r\n");
      if (is_hungry == 1) printf("鼠鼠饿肚子!\r\n");
    }

    dizzyCheck();

    if (is_mood == 3 && !is_dead) {
      uint32_t random_val = HAL_GetTick();
      if ((random_val % 10) == 1) {
        is_dead = 1;
        printf("? 仓鼠因过度悲伤选择了自杀...\r\n");
      }
    }
  }

}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
  static uint32_t t1 = 0;
  uint32_t t2 = HAL_GetTick();

  if (GPIO_Pin == K1_Pin) {
    if (t2 - t1 > 100) {
      if (HAL_GPIO_ReadPin(GPIOB,K1_Pin) == GPIO_PIN_SET && mood + 5 <= 85) {
          mood += 5;
          printf("抚摸成功!\r\n");
      }
    }
  }

  if (GPIO_Pin == K2_Pin) {
    if (t2 - t1 > 100) {
      if (HAL_GPIO_ReadPin(GPIOB,K2_Pin) == GPIO_PIN_SET ) {
        if (mood - 20 >= 0) mood-=20;
        if (mood - 20 <= 0) mood = 0;
        if (is_dizzy == 1) {
          is_dizzy = 0;
          printf("殴打成功!\r\n");
        }
      }
    }
  }

  if (GPIO_Pin == K3_Pin) {
    if (t2 - t1 > 100) {
      if (HAL_GPIO_ReadPin(GPIOB,K3_Pin) == GPIO_PIN_SET) {
        riseFlag = 1;
        checkFlag = 1;
      }
      if (HAL_GPIO_ReadPin(GPIOB,K3_Pin) == GPIO_PIN_RESET) {
        riseFlag = 0;
      }
    }
  }

  t1 = t2;

}

void basicReduce() {
  if (is_hungry == 2 && mood - 0.1f >= 0) mood -= 0.1f;
  if (is_thirsty == 2 && mood - 0.1f >= 0) mood -= 0.1f;
  if (hungry - 0.1f >= 0) hungry -= 0.1f;
  if (thirsty - 0.1f >= 0) thirsty -= 0.1f;
  // mood -= 0.1f;
}

void hungryCheck() {
  if (hungry >= 60 && hungry <= 100) is_hungry = 0;
  if (hungry >= 40 && hungry < 60) is_hungry = 1;
  if (hungry >= 20 && hungry < 40) is_hungry = 2;
  if (hungry >= 0 && hungry < 20) is_hungry = 3;
}

void thirstyCheck() {
  if (thirsty >= 60 && thirsty <= 100) is_thirsty = 0;
  if (thirsty >= 40 && thirsty < 60) is_thirsty = 1;
  if (thirsty >= 0 && thirsty < 40) is_thirsty = 2;
}

void moodCheck() {
  if (mood >= 60 && mood <= 100) is_mood = 0;
  if (mood >= 40 && mood < 60) is_mood = 1;
  if (mood >= 20 && mood < 40) is_mood = 2;
  if (mood >= 0 && mood < 20) is_mood = 3;
}

void dizzyCheck() {
  if (is_hungry == 3) {
    if (is_dizzy == 0) {
      is_dizzy = 1;
      dizzy_cut++;
    }
    if (is_dizzy == 1) {
      is_dizzy = 0;
    }
  }
  else {
    dizzy_cut = 0;
  }
}

void deadCheck() {
  if (hungry <= 0.1f) is_dead = 1;
  if (thirsty <= 0.1f) is_dead = 1;
  if (mood <= 0.1f) is_dead = 1;
  if (dizzy_cut >= 5) is_dead = 1;
}

// void colourCheck() {
//   if (riseFlag == 1) {
//     detected_color = detect_color(Buffer, sizeof(Buffer));
//   }
//   if (riseFlag == 0 && checkFlag == 1) {
//     switch(detected_color) {
//       case COLOR_BLACK: printf("检测到: 黑色(1)\n"); break;
//       case COLOR_WHITE: printf("检测到: 白色(2)\n"); break;
//       case COLOR_RED: printf("检测到: 红色(3)\n"); break;
//       case COLOR_GREEN: printf("检测到: 绿色(4)\n"); break;
//       case COLOR_BLUE: printf("检测到: 蓝色(5)\n"); break;
//       default: printf("未知颜色(0)\n"); break;
//     }
//     checkFlag = 0;
//   }
// }

void overflowCheck() { // ???????
  if (hungry <= 0) hungry = 0;
  if (hungry >= 100) hungry = 100;

  if (thirsty <= 0) thirsty = 0;
  if (thirsty >= 100) thirsty = 100;

  if (mood <= 0) mood = 0;
  if (mood >= 100) mood = 100;
}

void dead() {
  if (is_dead == 1) {
    if (end == 0) printf("鼠鼠我的命好苦!\r\n");
    end = 1;
    HAL_GPIO_WritePin(GPIOC,L1_Pin,GPIO_PIN_SET);
    HAL_TIM_Base_Stop(&htim2);
    HAL_TIM_Base_Stop(&htim3);
  }
}

void colourCheck(void) {
  if (riseFlag == 1) {
    HAL_UARTEx_ReceiveToIdle_IT(&huart2, Buffer, LENGTH);
    HAL_Delay(10);
    detected_color = detect_color(Buffer, LENGTH);
  }

  if (riseFlag == 0 && checkFlag == 1 && is_thirsty != 2) {
    switch(detected_color) {
      case COLOR_BLACK:
        printf("检测到: 黑色(1)\r\n");
        mood -= 20;
        hungry -= 20;
        if (mood <= 0) mood = 0;
        if (hungry <= 0) hungry = 0;
        break;
      case COLOR_WHITE:
        printf("检测到: 白色(2)\r\n");
        if (is_mood == 0) {
          mood += 12;
          hungry += 12;
        }
        if (is_mood == 1) {
          mood += 10;
          hungry += 10;
        }
        if (is_mood == 2) {
          mood += 8;
          hungry += 8;
        }
        if (mood >= 100) mood = 100;
        if (hungry >= 100) hungry = 100;
        break;
      case COLOR_RED:
        printf("检测到: 红色(3)\r\n");
        mood -= 10;
        thirsty -= 10;
        if (is_mood == 0) hungry += 6;
        if (is_mood == 1) hungry += 5;
        if (is_mood == 2) hungry += 4;
        if (mood <= 0) mood = 0;
        if (hungry >= 100) hungry = 100;
        if (thirsty <= 0) thirsty = 0;
        break;
      case COLOR_GREEN:
        printf("检测到: 绿色(4)\r\n");
        if (is_mood == 0) hungry += 30;
        if (is_mood == 1) hungry += 25;
        if (is_mood == 2) hungry += 20;
        if (hungry >= 100) hungry = 100;
        break;
      case COLOR_BLUE:
        printf("检测到: 蓝色(5)\r\n");
        if (is_mood == 0) thirsty += 24;
        if (is_mood == 1) thirsty += 20;
        if (is_mood == 2) thirsty += 16;
        if (thirsty >= 100) thirsty = 100;
        break;
      default:
        printf("未知颜色(0)\r\n");

        break;
    }
    checkFlag = 0;
    detected_color = COLOR_UNKNOWN;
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
