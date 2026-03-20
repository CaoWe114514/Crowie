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
	data_t = 0,
	para_t = 1,
	recd_t = 2
}ui_state;


/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define LP 4000
#define HP 8000

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

uint8_t lcdBuff[100] = "";

uint8_t hlFlag = 0;
uint8_t rkFlag = 0;
uint8_t plFlag = 0;
uint8_t hl_lock = 0;
uint8_t hl_lockFlag = 0;
uint8_t uiChangeFlag = 0;
uint8_t hlChangeFlag = 0;
uint8_t rChangeFlag = 0;
uint8_t kChangeFlag = 0;
uint8_t icFlag = 0;
uint8_t comlockFlag = 0;
uint8_t B1_lock = 0, B2_lock = 0, B3_lock = 0, B4_lock = 0; 
uint8_t L1_t = 0, L2_t = 0, L3_t = 0, L4_t = 0;  
uint8_t L2Flag = 0;

uint32_t B1_t = 0, B2_t = 0, B3_t = 0, B4_t = 0;
uint32_t icFre = 0;
uint32_t hl_t = 0;
uint32_t adcVal = 0;
float adcVlt = 0;
uint32_t arr = 0;

int P = 0;
int R = 1, K = 1;
int R_c = 1, K_c = 1;
int N = 0;

float MH = 0, ML = 0; // to V .01f
float MH_L = 0,ML_L = 0;
float V = 0; // .01f
float com_p = 0; 

uint16_t icVal1 = 0, icVal2 = 0, icDiff = 0;
uint16_t com = 0;

ui_state current_ui = data_t;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

void LEDisp(uint16_t GPIO_Pin);

void drawSJ(void);
void drawCS(void);
void drawJL(void);
void pressed(void);
void LEDidp(void);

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
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
	
	LCD_Init();
	
	LCD_SetBackColor(Black);
	LCD_SetTextColor(White);
	LCD_Clear(Black);

	HAL_TIM_IC_Start_IT(&htim3,TIM_CHANNEL_2);
	HAL_TIM_Base_Start(&htim2);
	HAL_TIM_PWM_Start(&htim2,TIM_CHANNEL_2);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
		pressed();
		
		HAL_ADC_Start(&hadc2);
		HAL_ADC_PollForConversion(&hadc2,100);
		adcVal = HAL_ADC_GetValue(&hadc2);
		HAL_ADC_Stop(&hadc2);
		adcVlt = (adcVal*3.3f)/4095;
		
		if(adcVlt >= 1 && adcVlt <= 3){
			com = (uint16_t)(((adcVlt - 1.0f)*37.5f) + 10.0f);
			com_p = ((float)com)/100.0f;
		}
		
		P = com;
		
		arr = TIM2 -> ARR;
		uint32_t ccr = (uint32_t)(com_p*arr);
		__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_2,ccr);
		
		if(uiChangeFlag){
			LCD_Clear(Black);
			current_ui = (ui_state)((int)((current_ui + 1) % 3));
			uiChangeFlag = 0;
		}
		if(rChangeFlag == 1){
			if(!plFlag){
				R++;
				if(R > 10)R = 1;
			}
			else{
				R--;
				if(R <= 0)R = 10;	
			}
			rChangeFlag = 0;
		}
		if(kChangeFlag == 1){
			if(!plFlag){
				K++;
				if(K > 10)K = 1;
			}
			else{
				K--;
				if(K <= 0)K = 10;	
			}
			kChangeFlag = 0;
		}
		
		switch(current_ui){
			case data_t:
				L1_t = 1;
				drawSJ();
				break;
			case para_t:
				drawCS();
				break;
			case recd_t:
				R_c = R, K_c = K;
				rkFlag = 0;
				drawJL();
				break;
		}
		
		
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
		LEDidp();
		
		
		
		if(!hlChangeFlag){
			if(V > ML){
				ML = V;
			}
		}
		else{
			if(V > MH){
				MH = V;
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

void pressed(void){
	if(hl_lock){
		if(!hl_lockFlag){
			hl_t = HAL_GetTick();
			hl_lockFlag = 1;
		}
		else{
			uint32_t dur = HAL_GetTick() - hl_t;
			if((dur / 1000) % 2)L2Flag = 1;
			else L2Flag = 0;
			if(dur > 5000)hl_lock = 0, hl_lockFlag = 0,hlChangeFlag = !hlChangeFlag,L2Flag = 0;;
		}
	}
	
	if(L2Flag)L2_t = 1;
	else L2_t = 0;
	
	if(comlockFlag){
		L3_t = 1;
	}
	//B1
	if(HAL_GPIO_ReadPin(GPIOB,B1_Pin) == GPIO_PIN_RESET){
		if(!B1_lock){
			B1_t = HAL_GetTick();
			B1_lock = 1;
		}
	}
	else{
		uint32_t dur = HAL_GetTick() - B1_t;
		if(B1_lock){
			if(dur >= 100)uiChangeFlag = 1;
		}
		B1_lock = 0;
	}
	//B2
	if(HAL_GPIO_ReadPin(GPIOB,B2_Pin) == GPIO_PIN_RESET){
		if(!B2_lock){
			B2_t = HAL_GetTick();
			B2_lock = 1;
		}
	}
	else{
		uint32_t dur = HAL_GetTick() - B2_t;
		if(B2_lock && (dur >= 100)){
			if(current_ui == data_t && hl_lock == 0)hlFlag = !hlFlag, hl_lock = 1, N++;
			if(current_ui == para_t)rkFlag = !rkFlag;
		}
		B2_lock = 0;
	}
	//B3
	if(HAL_GPIO_ReadPin(GPIOB,B3_Pin) == GPIO_PIN_RESET){
		if(!B3_lock){
			B3_t = HAL_GetTick();
			B3_lock = 1;
		}
	}
	else{
		uint32_t dur = HAL_GetTick() - B4_t;
		if(B3_lock && (dur >= 100)){
			if(rkFlag == 0)rChangeFlag = 1,plFlag = 0;
			if(rkFlag == 1)kChangeFlag = 1,plFlag = 0;
		}
		B3_lock = 0;
	}
	//B4
	if(HAL_GPIO_ReadPin(GPIOA,B4_Pin) == GPIO_PIN_RESET){
		if(!B4_lock){
			B4_t = HAL_GetTick();
			B4_lock = 1;
		}
	}
	else{
		uint32_t dur = HAL_GetTick() - B4_t;
		if(B4_lock){
			if(dur >= 100 && dur <= 2000){
				if(current_ui == para_t){
					if(rkFlag == 0)rChangeFlag = 1,plFlag = 1;
					if(rkFlag == 1)kChangeFlag = 1,plFlag = 1;
				}
				if(current_ui == data_t && comlockFlag == 1)comlockFlag = 0;
			}
			if(dur >= 2000){
				comlockFlag = 1;
			}
		}
		B4_lock = 0;
	}
	
	
}

void drawSJ(void){
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        DATA     ");
	LCD_DisplayStringLine(Line1,lcdBuff);
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	if(!hlChangeFlag){
		TIM2 -> ARR = 1000000/LP + 1;
		sprintf((char*)lcdBuff,"     M=L     ");
	}
	else{
		TIM2 -> ARR = 1000000/HP + 1;
		sprintf((char*)lcdBuff,"     M=H     ");
	}
	LCD_DisplayStringLine(Line3,lcdBuff);
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"     P=%d%%     ",P);
	LCD_DisplayStringLine(Line4,lcdBuff);
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"     V=%.01f     ",V);
	LCD_DisplayStringLine(Line5,lcdBuff);
}

void drawCS(void){
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        PARA     ");
	LCD_DisplayStringLine(Line1,lcdBuff);
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"     R=%d     ",R_c);
	LCD_DisplayStringLine(Line3,lcdBuff);
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"     K=%d     ",K_c);
	LCD_DisplayStringLine(Line4,lcdBuff);
}

void drawJL(void){
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        RECD     ");
	LCD_DisplayStringLine(Line1,lcdBuff);
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"     N=%d     ",N);
	LCD_DisplayStringLine(Line3,lcdBuff);
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"     MH=%.01f     ",MH);
	LCD_DisplayStringLine(Line4,lcdBuff);
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"     ML=%.01f     ",ML);
	LCD_DisplayStringLine(Line5,lcdBuff);
}


void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim){
	if(htim == &htim3){
		if(htim -> Channel == HAL_TIM_ACTIVE_CHANNEL_2){
			if(!icFlag){
				icVal1 = HAL_TIM_ReadCapturedValue(&htim3,TIM_CHANNEL_2);
				icFlag = 1;
			}
			else{
				icVal2 = HAL_TIM_ReadCapturedValue(&htim3,TIM_CHANNEL_2);	
				icDiff = icVal2 - icVal1;
				icFre = 1000000/icDiff;
				V = (icFre*6.18f*R_c)/(100*K_c);
				icFlag = 0;
			}
		}
	}
}

//LED锁存器
void LEDisp(uint16_t GPIO_Pin){
	HAL_GPIO_WritePin(GPIOC,GPIO_PIN_All,GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOC,GPIO_Pin,GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOD,EL_Pin,GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOD,EL_Pin,GPIO_PIN_RESET);
}
void LEDidp(void){
	uint16_t LED = 0;
	if(L1_t){
		LED |= L1_Pin;
		L1_t = 0;
	}
	if(L2_t){
		LED |= L2_Pin;
		L2_t = 0;
	}
	if(L3_t){
		LED |= L3_Pin;
		L3_t = 0;
	}
	if(L4_t){
		LED |= L4_Pin;
		L4_t = 0;
	}
	
	LEDisp(LED);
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
