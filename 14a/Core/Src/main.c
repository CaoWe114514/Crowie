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
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "lcd.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

typedef enum{
	SJ_t = 0,
	CS_t = 1,
	JL_t = 2
}ui_state;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

uint8_t lcdBuff[100] = "";
uint8_t M[10] = "";

uint8_t HorLFlag = 0;
uint8_t uiChangeFlag = 0;
uint8_t B1_lock = 0, B2_lock = 0, B3_lock = 0, B4_lock = 0; 
uint8_t icFlag = 0;

uint32_t B1_t = 0, B2_t = 0, B3_t = 0, B4_t = 0; 
uint32_t icFre = 0;
uint32_t adcVal = 0;
float adcVlt = 0;

int P = 0; 
float	V = 0;
int R = 1, K = 1;
int N = 0;
float MH = 0, ML = 0;

ui_state current_ui = SJ_t;

uint16_t icVal1 = 0, icVal2 = 0, icDiff = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

void drawSJ(void);
void drawCS(void);
void drawJL(void);
void flag(void);
void state(void);
void pressed(void);
void adc(void);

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
  MX_ADC2_Init();
  MX_TIM2_Init();
  MX_TIM16_Init();
  /* USER CODE BEGIN 2 */
	
	LCD_Init();
	
	LCD_SetBackColor(Black);
	LCD_SetTextColor(White);
	LCD_Clear(Black);
	
	HAL_TIM_IC_Start_IT(&htim16,TIM_CHANNEL_1);
	HAL_TIM_Base_Start(&htim2);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
		adc();
		pressed();
		flag();
		state();
	
		
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
		HAL_Delay(50);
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

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV1;
  RCC_OscInitStruct.PLL.PLLN = 10;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void adc(void){
	HAL_ADC_Start(&hadc2);
	HAL_ADC_PollForConversion(&hadc2,100);
	adcVal = HAL_ADC_GetValue(&hadc2);
	adcVlt = adcVal * 3.3f/ 4095;
	HAL_ADC_Stop(&hadc2);
	
	if(adcVlt >= 1.0f && adcVlt <= 3.0f){
		
	}
}

void pressed(void){
	if(HAL_GPIO_ReadPin(GPIOB,B1_Pin) == GPIO_PIN_RESET){
		if(!B1_lock){
			B1_t = HAL_GetTick();
			B1_lock = 1;
		}
	}
	else{
		if(B1_lock){
			uint32_t dur = HAL_GetTick() - B1_t; 
			if(dur >= 100){
				uiChangeFlag = 1;
			}
		}
		B1_lock = 0;
	}
}

void drawSJ(void){
	memset((char*)lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        DATA     ");
	LCD_DisplayStringLine(Line1,lcdBuff);
	
	memset((char*)lcdBuff,0,sizeof(lcdBuff));
	if(HorLFlag)sprintf((char*)lcdBuff,"        M=H     ");
	else sprintf((char*)lcdBuff,"        M=L     ");
	LCD_DisplayStringLine(Line3,lcdBuff);
	
	memset((char*)lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        P=%d%%     ",P);
	LCD_DisplayStringLine(Line4,lcdBuff);
	
	memset((char*)lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        V=%.01f     ",V);
	LCD_DisplayStringLine(Line5,lcdBuff);
}

void drawCS(void){
	
	memset((char*)lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        PARA     ");
	LCD_DisplayStringLine(Line1,lcdBuff);
	
	memset((char*)lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        R=%d     ",R);
	LCD_DisplayStringLine(Line3,lcdBuff);
	
	memset((char*)lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        K=%d     ",K);
	LCD_DisplayStringLine(Line4,lcdBuff);
	
}

void drawJL(void){
	memset((char*)lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        RECD     ");
	LCD_DisplayStringLine(Line1,lcdBuff);
	
	memset((char*)lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        N=%d     ",N);
	LCD_DisplayStringLine(Line3,lcdBuff);
	
	memset((char*)lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        MH=%d     ",MH);
	LCD_DisplayStringLine(Line4,lcdBuff);
	
	memset((char*)lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        ML=%d     ",ML);
	LCD_DisplayStringLine(Line5,lcdBuff);
}

void flag(void){
	if(uiChangeFlag){
		LCD_Clear(Black);
		current_ui = (ui_state)((((int)current_ui + 1) % 3));
		uiChangeFlag = 0;
	}
}

void state(void){
	switch(current_ui){
		case SJ_t:
			drawSJ();
			break;
		case CS_t:
			drawCS();
			break;
		case JL_t:
			drawJL();
			break;
	}
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	if(htim == &htim16){
		if(htim -> Channel == HAL_TIM_ACTIVE_CHANNEL_1){
			if(!icFlag){
				icVal1 = HAL_TIM_ReadCapturedValue(&htim16,TIM_CHANNEL_1);
				icFlag = 1;
			}
			else{
				icVal2 = HAL_TIM_ReadCapturedValue(&htim16,TIM_CHANNEL_1);
				icDiff = icVal2 - icVal1;
				icFre = 1000000/icDiff;
				V = (float)(icFre*6.18f*R) / (float)(100*K);
				icFlag = 0;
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
