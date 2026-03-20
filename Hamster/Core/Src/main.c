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
#include <string.h>
#include <stdlib.h>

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

typedef struct {
  float hunger;      // 饥饿值
  float thirst;      // 缺水值
  float mood;        // 心情值
  uint8_t is_alive;    // 是否存活
  uint8_t faint_count; // 饿晕次数
  uint8_t is_faint;    // 是否晕倒
  uint32_t faint_timer;// 晕倒计时
} HamsterState;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define LENGTH 64
#define HUNGER_DECREASE 0.1f
#define THIRST_DECREASE 0.1f
#define MOOD_DECREASE 0.1f

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

HamsterState hamster = {60.0f, 60.0f, 60.0f, 1, 0, 0, 0};
uint32_t hunger_timer = 0;
uint32_t thirst_timer = 0;
uint32_t mood_timer = 0;
uint32_t status_timer = 0;
uint32_t faint_state_timer = 0;
uint32_t message_timer = 0;
uint8_t is_feeding = 0;
uint8_t color_data[64];
uint8_t data_ready = 0;
uint32_t received_size = 0;

// 按键状态防抖
uint32_t last_key_time = 0;
#define DEBOUNCE_TIME 200

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

void Print_Status(void);
void Check_Hamster_Status(void);
void Update_Hamster_Status(void);
void Hit_Hamster(void);
void Pet_Hamster(void);
void Feed_Hamster(color_t food_type);
color_t detect_color(const uint8_t* sensor_data, uint32_t data_len);
void Process_Key1(void);
void Process_Key2(void);
void Process_Key3(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

// 重定向printf
int __io_putchar(int ch) {
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}

// GY33数据接收回调
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
  if(huart->Instance == USART2)
  {
    received_size = Size;
    data_ready = 1;

    // 重新启动接收
    HAL_UARTEx_ReceiveToIdle_IT(&huart2, color_data, LENGTH);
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

  // 启动GY33数据接收
  HAL_UARTEx_ReceiveToIdle_IT(&huart2, color_data, LENGTH);

  printf("仓鼠起床了！\r\n");
  HAL_GPIO_WritePin(GPIOC,L1_Pin, GPIO_PIN_SET); // 点亮LED

  uint32_t last_update_time = HAL_GetTick();
  uint32_t last_status_time = HAL_GetTick();
  uint32_t last_message_time = HAL_GetTick();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    uint32_t current_time = HAL_GetTick();

    // 每100ms更新状态
    if(current_time - last_update_time >= 100) {
      last_update_time = current_time;
      Update_Hamster_Status();
    }

    // 每0.5s打印状态
    if(current_time - last_status_time >= 500) {
      last_status_time = current_time;
      Print_Status();
    }

    // 检查仓鼠状态
    Check_Hamster_Status();

    // 处理按键
    if(HAL_GPIO_ReadPin(GPIOB, K1_Pin) == GPIO_PIN_RESET) { // KEY1
      if(current_time - last_key_time > DEBOUNCE_TIME) {
        Process_Key1();
        last_key_time = current_time;
      }
    }
    else if(HAL_GPIO_ReadPin(GPIOB, K2_Pin) == GPIO_PIN_RESET) { // KEY2
      if(current_time - last_key_time > DEBOUNCE_TIME) {
        Process_Key2();
        last_key_time = current_time;
      }
    }
    else if(HAL_GPIO_ReadPin(GPIOB, K3_Pin) == GPIO_PIN_RESET) { // KEY3
      if(current_time - last_key_time > DEBOUNCE_TIME) {
        Process_Key3();
        last_key_time = current_time;
      }
    }

    HAL_Delay(10);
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

void Print_Status(void)
{
  if(hamster.is_alive) {
    printf("饥饿值: %.1f, 缺水值: %.1f, 心情值: %.1f\r\n",
           hamster.hunger, hamster.thirst, hamster.mood);
  }
}

void Update_Hamster_Status(void)
{
  if(!hamster.is_alive) return;

  // 饥饿值下降
  if(hamster.hunger > HUNGER_DECREASE) {
    hamster.hunger -= HUNGER_DECREASE;
  } else {
    hamster.hunger = 0;
  }

  // 缺水值下降
  if(hamster.thirst > THIRST_DECREASE) {
    hamster.thirst -= THIRST_DECREASE;
  } else {
    hamster.thirst = 0;
  }
}

void Check_Hamster_Status(void)
{
  static uint32_t last_faint_time = 0;
  static uint32_t last_hunger_msg = 0;
  static uint32_t last_thirst_msg = 0;
  static uint32_t last_suicide_check = 0;
  uint32_t current_time = HAL_GetTick();

  if(!hamster.is_alive) return;

  // 饥饿值状态
  if(hamster.hunger < 20) {
    // 饿晕状态
    if(current_time - last_faint_time >= 2000) {
      last_faint_time = current_time;
      hamster.is_faint = !hamster.is_faint;

      if(hamster.is_faint) {
        hamster.faint_count++;
        printf("仓鼠饿晕了！\r\n");

        if(hamster.faint_count >= 5) {
          hamster.is_alive = 0;
          HAL_GPIO_WritePin(GPIOC, L1_Pin, GPIO_PIN_RESET);
          printf("鼠鼠我的命好苦\r\n");
        }
      }
    }
  } else if(hamster.hunger < 40) {
    // 20-40饥饿值
    if(current_time - last_hunger_msg >= 2000) {
      last_hunger_msg = current_time;
      printf("仓鼠饿肚子，不开心\r\n");
    }
    // 心情下降
    if(hamster.mood > MOOD_DECREASE) {
      hamster.mood -= MOOD_DECREASE;
    } else {
      hamster.mood = 0;
    }
  }

  // 缺水值状态
  if(hamster.thirst < 40) {
    if(current_time - last_thirst_msg >= 2000) {
      last_thirst_msg = current_time;
      printf("仓鼠渴渴\r\n");
    }

    // 太渴了拒绝干饭，心情下降
    if(hamster.mood > MOOD_DECREASE) {
      hamster.mood -= MOOD_DECREASE;
    } else {
      hamster.mood = 0;
    }
  }

  // 心情值状态
  if(hamster.mood < 20) {
    if(current_time - last_suicide_check >= 1000) {
      last_suicide_check = current_time;
      // 10%概率自杀
      if((rand() % 10) == 0) {
        hamster.is_alive = 0;
        HAL_GPIO_WritePin(GPIOC,L1_Pin, GPIO_PIN_RESET);
        printf("鼠鼠我的命好苦\r\n");
      }
    }
  }
}

void Process_Key1(void)
{
  Pet_Hamster();
}

void Process_Key2(void)
{
  Hit_Hamster();
}

void Process_Key3(void)
{
  static uint8_t feeding = 0;

  if(!feeding) {
    // 开始投喂
    feeding = 1;
    printf("开始投喂，请将食物放在传感器前...\r\n");
  } else {
    // 结束投喂并识别颜色
    feeding = 0;
    if(data_ready) {
      color_t food_type = detect_color(color_data, received_size);
      Feed_Hamster(food_type);
      data_ready = 0;
    } else {
      printf("未检测到颜色数据\r\n");
    }
  }
}

void Pet_Hamster(void)
{
  if(hamster.mood < 80 && hamster.is_alive && !hamster.is_faint) {
    hamster.mood += 5;
    if(hamster.mood > 100) hamster.mood = 100;
    printf("抚摸成功\r\n");
  }
}

void Hit_Hamster(void)
{
  if(hamster.is_alive) {
    if(hamster.mood >= 20) {
      hamster.mood -= 20;
    } else {
      hamster.mood = 0;
    }

    // 如果晕倒，殴打可以唤醒
    if(hamster.is_faint) {
      hamster.is_faint = 0;
      hamster.faint_count = 0;
      printf("殴打成功 - 仓鼠被唤醒了\r\n");
    } else {
      printf("殴打成功\r\n");
    }

    // 检查心情值是否低于0
    if(hamster.mood <= 0) {
      hamster.is_alive = 0;
      HAL_GPIO_WritePin(GPIOC, L1_Pin, GPIO_PIN_RESET);
      printf("鼠鼠我的命好苦\r\n");
    }
  }
}

void Feed_Hamster(color_t food_type)
{
  if(!hamster.is_alive) return;

  // 如果太渴了拒绝干饭
  if(hamster.thirst < 40 && food_type != COLOR_BLUE) {
    printf("仓鼠太渴了，拒绝干饭！\r\n");
    return;
  }

  // 如果饿晕了只能接收投喂
  if(hamster.is_faint && food_type != COLOR_WHITE && food_type != COLOR_GREEN) {
    printf("仓鼠饿晕了，只能吃甜食或蔬菜！\r\n");
    return;
  }

  float mood_effect = 1.0f;
  if(hamster.mood >= 60) {
    mood_effect = 1.2f; // 心情好效果增强
  } else if(hamster.mood < 40) {
    mood_effect = 0.8f; // 心情差效果减弱
  }

  switch(food_type) {
    case COLOR_WHITE: // 甜食
      hamster.mood += 10 * mood_effect;
      hamster.hunger += 10;
      printf("投喂甜食: 心情+%.1f, 饥饿+10\r\n", 10 * mood_effect);
      break;
    case COLOR_BLACK: // 黑暗料理
      hamster.mood -= 20;
      hamster.hunger -= 20;
      printf("投喂黑暗料理: 心情-20, 饥饿-20\r\n");
      break;
    case COLOR_RED: // 辣椒
      hamster.mood -= 10;
      hamster.hunger += 5;
      hamster.thirst -= 10;
      printf("投喂辣椒: 心情-10, 饥饿+5, 缺水-10\r\n");
      break;
    case COLOR_GREEN: // 蔬菜
      hamster.hunger += 25 * mood_effect;
      printf("投喂蔬菜: 饥饿+%.1f\r\n", 25 * mood_effect);
      break;
    case COLOR_BLUE: // 水
      hamster.thirst += 20;
      printf("投喂水: 缺水+20\r\n");
      break;
    default: // 其他颜色
      printf("挑食不吃: 没有效果\r\n");
      break;
  }

  // 限制数值范围
  if(hamster.mood > 100) hamster.mood = 100;
  if(hamster.mood < 0) hamster.mood = 0;
  if(hamster.hunger > 100) hamster.hunger = 100;
  if(hamster.hunger < 0) hamster.hunger = 0;
  if(hamster.thirst > 100) hamster.thirst = 100;
  if(hamster.thirst < 0) hamster.thirst = 0;

  // 投喂后唤醒仓鼠
  if(hamster.is_faint) {
    hamster.is_faint = 0;
    hamster.faint_count = 0;
  }
}

color_t detect_color(const uint8_t* sensor_data, uint32_t data_len) {
  // 简化的颜色检测逻辑
  // 实际使用时需要根据GY33的实际数据格式调整

  if(data_len < 8) return COLOR_UNKNOWN;

  // 假设数据包含RGB值
  uint16_t r = 0, g = 0, b = 0;

  // 简单的数据解析 - 需要根据实际GY33输出格式调整
  for(uint32_t i = 0; i < data_len - 2; i++) {
    if(sensor_data[i] == 0x5A && sensor_data[i+1] == 0x5A) {
      // 找到帧头，解析RGB数据
      if(i + 8 <= data_len) {
        r = (sensor_data[i+4] << 8) | sensor_data[i+5];
        g = (sensor_data[i+6] << 8) | sensor_data[i+7];
        b = (sensor_data[i+8] << 8) | sensor_data[i+9];
        break;
      }
    }
  }

  // 调试输出
  printf("RGB: %d, %d, %d\r\n", r, g, b);

  // 颜色判断逻辑
  if(r < 100 && g < 100 && b < 100) {
    return COLOR_BLACK;
  }
  else if(r > 500 && g > 500 && b > 500) {
    return COLOR_WHITE;
  }
  else if(r > g * 1.5 && r > b * 1.5) {
    return COLOR_RED;
  }
  else if(g > r * 1.5 && g > b * 1.5) {
    return COLOR_GREEN;
  }
  else if(b > r * 1.5 && b > g * 1.5) {
    return COLOR_BLUE;
  }

  return COLOR_UNKNOWN;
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