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
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define MOTOR_PORT GPIOA
#define PIN_A GPIO_PIN_0
#define PIN_B GPIO_PIN_1
#define PIN_C GPIO_PIN_2
#define PIN_D GPIO_PIN_3

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

void Stepper_Step(uint8_t direction, uint16_t delay);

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
  /* USER CODE BEGIN 2 */
	
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
		
		for(int i=0; i<4096; i++) {
          Stepper_Step(1, 0); // 方向1，延时2ms
      }
//      HAL_Delay(1000);
      
    
//      for(int i=0; i<4096; i++) {
//          Stepper_Step(0, 2);
//      }
//      HAL_Delay(1000);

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

void Stepper_Step(uint8_t direction, uint16_t delay){
    // 8拍模式的相位数据 (IN1, IN2, IN3, IN4) 对应的二进制状态
    // 这里的逻辑需要根据上面的时序表转换成 GPIO 操作
    // 为了代码简单，我们用 switch case 来执行 8 个步骤
    
    static int8_t step_index = 0; // 记录当前在第几拍 (0-7)

    if (direction == 1) {
        step_index++;
        if (step_index > 7) step_index = 0;
    } else {
        step_index--;
        if (step_index < 0) step_index = 7;
    }

    switch (step_index)
    {
        case 0: // A通电
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_A, GPIO_PIN_SET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_B, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_C, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_D, GPIO_PIN_RESET);
            break;
        case 1: // AB通电
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_A, GPIO_PIN_SET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_B, GPIO_PIN_SET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_C, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_D, GPIO_PIN_RESET);
            break;
        case 2: // B通电
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_A, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_B, GPIO_PIN_SET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_C, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_D, GPIO_PIN_RESET);
            break;
        case 3: // BC通电
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_A, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_B, GPIO_PIN_SET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_C, GPIO_PIN_SET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_D, GPIO_PIN_RESET);
            break;
        case 4: // C通电
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_A, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_B, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_C, GPIO_PIN_SET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_D, GPIO_PIN_RESET);
            break;
        case 5: // CD通电
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_A, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_B, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_C, GPIO_PIN_SET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_D, GPIO_PIN_SET);
            break;
        case 6: // D通电
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_A, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_B, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_C, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_D, GPIO_PIN_SET);
            break;
        case 7: // DA通电
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_A, GPIO_PIN_SET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_B, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_C, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(MOTOR_PORT, PIN_D, GPIO_PIN_SET);
            break;
    }
    HAL_Delay(delay); // 控制转速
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

