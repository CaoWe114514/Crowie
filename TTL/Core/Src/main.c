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
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include <stdio.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

typedef enum {
  COLOR_UNKNOWN = 0,
  COLOR_BLACK = 1,
  COLOR_WHITE = 2,
  COLOR_RED = 3,
  COLOR_GREEN = 4,
  COLOR_BLUE = 5
} color_t;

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

uint8_t Buffer[LENGTH];

uint8_t data_ready = 0;
uint32_t received_size = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
color_t detect_color(const uint8_t* sensor_data, uint32_t data_len);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
  if(huart->Instance == USART2)
  {
    received_size = Size;
    data_ready = 1;

    // 重新启动接收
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
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  printf("GY33颜色传感器启动...\r\n");
  HAL_UARTEx_ReceiveToIdle_IT(&huart2,Buffer,LENGTH);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1) {
    /* USER CODE END WHILE */

    if (data_ready == 1) {
      data_ready = 0;
      color_t detected_color = detect_color(Buffer, sizeof(Buffer));

      switch(detected_color) {
        case COLOR_BLACK: printf("检测到: 黑色(1)\n"); break;
        case COLOR_WHITE: printf("检测到: 白色(2)\n"); break;
        case COLOR_RED: printf("检测到: 红色(3)\n"); break;
        case COLOR_GREEN: printf("检测到: 绿色(4)\n"); break;
        case COLOR_BLUE: printf("检测到: 蓝色(5)\n"); break;
        default: printf("未知颜色(0)\n"); break;
      }
      HAL_Delay(500);

    }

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

int fputc(int ch, FILE *f) {
  HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 1);
  return ch;
}

color_t detect_color(const uint8_t* sensor_data, uint32_t data_len) {
  // 查找数据类型0x15的帧
  for (uint32_t i = 0; i + 12 <= data_len; i++) {
    // 检查帧头和数据类型
    if (sensor_data[i] == 0x5A &&
        sensor_data[i+1] == 0x5A &&
        sensor_data[i+2] == 0x15 &&
        sensor_data[i+3] == 0x08) {

      // 提取RGB值（16位，高字节在前）
      uint16_t r = (sensor_data[i+4] << 8) | sensor_data[i+5];
      uint16_t g = (sensor_data[i+6] << 8) | sensor_data[i+7];
      uint16_t b = (sensor_data[i+8] << 8) | sensor_data[i+9];
      uint16_t clear = (sensor_data[i+10] << 8) | sensor_data[i+11];

      // 颜色判断逻辑
      // 1. 先判断黑色（所有通道值都很低）
      if (r < 100 && g < 100 && b < 100) {
        return COLOR_BLACK;
      }

      // 2. 判断白色（所有通道值都高且接近）
      if (r > 500 && g > 500 && b > 500) {
        // 检查三个通道是否接近（差值小于30%）
        uint16_t max_val = (r > g) ? ((r > b) ? r : b) : ((g > b) ? g : b);
        uint16_t min_val = (r < g) ? ((r < b) ? r : b) : ((g < b) ? g : b);

        if ((max_val - min_val) * 3 < max_val) {
          return COLOR_WHITE;
        }
      }

      // 3. 计算RGB比例判断彩色
      // 避免除零，使用乘法比较
      if (g > 0 && b > 0) {
        // 红色判断：R显著大于G和B
        if (r * 3 > g * 4 && r * 3 > b * 4) {
          return COLOR_RED;
        }

        // 绿色判断：G显著大于R和B
        if (g * 3 > r * 4 && g * 3 > b * 4) {
          return COLOR_GREEN;
        }

        // 蓝色判断：B显著大于R和G
        if (b * 3 > r * 4 && b * 3 > g * 4) {
          return COLOR_BLUE;
        }
      }

      break; // 找到颜色帧后退出循环
        }
  }

  return COLOR_UNKNOWN;
}

// /* USER CODE END 4 */
// color_t detect_color(const uint8_t* sensor_data, uint32_t data_len) {
//   // 查找数据类型0x15的帧
//   for (uint32_t i = 0; i + 12 <= data_len; i++) {
//     // 检查帧头和数据类型
//     if (sensor_data[i] == 0x5A &&
//         sensor_data[i+1] == 0x5A &&
//         sensor_data[i+2] == 0x15 &&
//         sensor_data[i+3] == 0x08) {
//
//       // 提取RGB值（16位，高字节在前）
//       uint16_t r = (sensor_data[i+4] << 8) | sensor_data[i+5];
//       uint16_t g = (sensor_data[i+6] << 8) | sensor_data[i+7];
//       uint16_t b = (sensor_data[i+8] << 8) | sensor_data[i+9];
//       uint16_t clear = (sensor_data[i+10] << 8) | sensor_data[i+11];
//
//       // 颜色判断逻辑
//       // 1. 先判断黑色（所有通道值都很低）
//       if (r < 100 && g < 100 && b < 100) {
//         return COLOR_BLACK;
//       }
//
//       // 2. 判断白色（所有通道值都高且接近）
//       if (r > 500 && g > 500 && b > 500) {
//         // 检查三个通道是否接近（差值小于30%）
//         uint16_t max_val = (r > g) ? ((r > b) ? r : b) : ((g > b) ? g : b);
//         uint16_t min_val = (r < g) ? ((r < b) ? r : b) : ((g < b) ? g : b);
//
//         if ((max_val - min_val) * 3 < max_val) {
//           return COLOR_WHITE;
//         }
//       }
//
//       // 3. 计算RGB比例判断彩色
//       // 避免除零，使用乘法比较
//       if (g > 0 && b > 0) {
//         // 红色判断：R显著大于G和B
//         if (r * 3 > g * 4 && r * 3 > b * 4) {
//           return COLOR_RED;
//         }
//
//         // 绿色判断：G显著大于R和B
//         if (g * 3 > r * 4 && g * 3 > b * 4) {
//           return COLOR_GREEN;
//         }
//
//         // 蓝色判断：B显著大于R和G
//         if (b * 3 > r * 4 && b * 3 > g * 4) {
//           return COLOR_BLUE;
//         }
//       }
//
//       break; // 找到颜色帧后退出循环
//         }
//   }
//
//   return COLOR_UNKNOWN;
// }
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
