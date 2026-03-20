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
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "lcd.h"
#include "stdio.h"
#include "string.h"
#include "stdlib.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

typedef enum{
	dataf_t = 0,
	para_t = 1,
	recd_t = 2
}ui_state;

typedef enum{
	PD_t = 0,
	PH_t = 1,
	PX_t = 2
}cs_state;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

extern uint8_t timeFlag;

ui_state current_ui = dataf_t;
cs_state current_cs = PD_t;

uint8_t lcdBuff[100] = "";

int aF = 0;
int bF = 0;
int aC = 0;
int bC = 0;

int aF_i = 0, aF_t = 0, bF_i = 0, bF_t = 0;
int aF_i_i = 0,aF_i_t = 0, aF_t_i = 0, aF_t_t = 0, bF_i_i = 0,bF_i_t = 0, bF_t_i = 0,bF_t_t = 0;

int aC_i = 0, aC_t = 0, bC_i = 0, bC_t = 0;
int aC_t_i = 0, aC_t_t = 0, bC_t_i = 0, bC_t_t = 0;

uint32_t PD = 1000, PH = 5000;
int  PX = 0;

uint32_t NDA = 0, NDB = 0, NHA = 0, NHB = 0;

uint32_t B4_t, B3_t, B2_t, B1_t;
uint32_t B4_lock, B3_lock, B2_lock, B1_lock;
uint16_t LED = 0;

uint8_t uiChangeFlag = 0;
uint8_t csChangeFlag = 0;
uint8_t capFlagA = 0, capFlagB = 0;
uint8_t scanFlagA = 0, scanFlagB = 0;
uint8_t ForCFlag = 0;
uint8_t pFlag = 0, lFlag = 0;
uint8_t firstFlag = 0;
uint8_t L1 = 0,L2 = 0,L3 = 0,L8 = 0; 

uint32_t aVal1 = 0, aVal2 = 0, bVal1 = 0, bVal2 = 0;
uint32_t aDiff = 0, bDiff = 0;
int32_t aFre = 0,bFre = 0;

int lastA = 0,lastB = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

void drawDATAf(void);
void drawDATAc(void);
void drawPARA(void);
void drawRECD(void);
void pressed(void);
void Hz2KHz(void);
void F2C(void);
void scanPH(void);
void scanPD(void);
void flag(void);
void scanLED(void);
void BriLED(uint16_t GPIO_Pin);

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
  MX_TIM2_Init();
  MX_TIM16_Init();
	
	LCD_Init();
  /* USER CODE BEGIN 2 */
	HAL_TIM_IC_Start_IT(&htim2,TIM_CHANNEL_1);
	HAL_TIM_IC_Start_IT(&htim16,TIM_CHANNEL_1);
	
	LCD_Clear(Black);
	LCD_SetBackColor(Black);
	LCD_SetTextColor(White);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
		pressed();
		Hz2KHz();
		F2C();
		scanPH();
		scanPD();
		scanLED();
		BriLED(LED);
		flag();
		
		
		switch(current_ui){
			case dataf_t:
				L1 = 1;
				if(!ForCFlag){
				drawDATAf();
				}
				else if(ForCFlag){
				drawDATAc();
				}
				break;
			case para_t:
				ForCFlag = 0;
				drawPARA();
				break;
			case recd_t:
				drawRECD();
				break;
			default:
				break;
		}
	
		
		HAL_Delay(50);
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

//画面绘制
void drawDATAf(void){
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        DATA         ");
	LCD_DisplayStringLine(Line1,lcdBuff);
	
	if(aF >= 1000){
		memset(lcdBuff,0,sizeof(lcdBuff));
		sprintf((char*)lcdBuff,"     A=%d%d.%d%dKHz     ",aF_i_i,aF_i_t,aF_t_i,aF_t_t);
		LCD_DisplayStringLine(Line3,lcdBuff);
	}
	else{
		memset(lcdBuff,0,sizeof(lcdBuff));
		if(aF >= 0){
		sprintf((char*)lcdBuff,"     A=%dHz         ",aF);
		}
		else{
			sprintf((char*)lcdBuff,"     A=NULL         ");
		}
		LCD_DisplayStringLine(Line3,lcdBuff);
		
	}
	
	if(bF >= 1000){
		memset(lcdBuff,0,sizeof(lcdBuff));
		sprintf((char*)lcdBuff,"     B=%d%d.%d%dKHz     ",bF_i_i,bF_i_t,bF_t_i,bF_t_t);
		LCD_DisplayStringLine(Line4,lcdBuff);
	}
	else{
		memset(lcdBuff,0,sizeof(lcdBuff));
		if((bF + PX) >= 0){
		sprintf((char*)lcdBuff,"     B=%dHz         ",bF + PX);
		}
		else{
		sprintf((char*)lcdBuff,"     B=NULL         ");
		}
		LCD_DisplayStringLine(Line4,lcdBuff);
	}
}

void drawDATAc(void){
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        DATA         ");
	LCD_DisplayStringLine(Line1,lcdBuff);
	if(aC >= 1000){
		memset(lcdBuff,0,sizeof(lcdBuff));
		sprintf((char*)lcdBuff,"     A=%d.%d%dmS         ",aC_i,aC_t_i,aC_t_t);
		LCD_DisplayStringLine(Line3,lcdBuff);

	}
	else{
	
		memset(lcdBuff,0,sizeof(lcdBuff));
		if(aF >= 0){
		sprintf((char*)lcdBuff,"     A=%duS         ",aC);
		}
		else{
			sprintf((char*)lcdBuff,"     A=NULL         ");
		}
		LCD_DisplayStringLine(Line3,lcdBuff);
	}
	if(bC >= 1000){
		memset(lcdBuff,0,sizeof(lcdBuff));
		sprintf((char*)lcdBuff,"     B=%d.%d%dmS         ",bC_i,bC_t_i,bC_t_t);
		LCD_DisplayStringLine(Line4,lcdBuff);

	}
	else{
		
		memset(lcdBuff,0,sizeof(lcdBuff));
		if((bF + PX) >= 0){
		sprintf((char*)lcdBuff,"     B=%duS         ",bC);
		}
		else{
		sprintf((char*)lcdBuff,"     B=NULL         ");
		}
		LCD_DisplayStringLine(Line4,lcdBuff);
	}
}

void drawPARA(void){
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        PARA         ");
	LCD_DisplayStringLine(Line1,lcdBuff);
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"     PD=%dHz         ",PD);
	LCD_DisplayStringLine(Line3,lcdBuff);
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"     PH=%dHz         ",PH);
	LCD_DisplayStringLine(Line4,lcdBuff);
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"     PX=%dHz         ",PX);
	LCD_DisplayStringLine(Line5,lcdBuff);
}

void drawRECD(void){
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"        RECD     ");
	LCD_DisplayStringLine(Line1,lcdBuff);
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"     NDA=%d     ",NDA);
	LCD_DisplayStringLine(Line3,lcdBuff);
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"     NDB=%d     ",NDB);
	LCD_DisplayStringLine(Line4,lcdBuff);
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"     NHA=%d     ",NHA);
	LCD_DisplayStringLine(Line5,lcdBuff);
	
	memset(lcdBuff,0,sizeof(lcdBuff));
	sprintf((char*)lcdBuff,"     NHB=%d     ",NHB);
	LCD_DisplayStringLine(Line6,lcdBuff);
}

//按键处理
void pressed(void){
	
		if(HAL_GPIO_ReadPin(GPIOA,B4_Pin) == GPIO_PIN_RESET){
			if(B4_lock == 0 && (HAL_GetTick() - B4_t) > 100){
				uiChangeFlag = 1;
				B4_lock = 1;
			}
			else{
				B4_lock = 0;
				B4_t = HAL_GetTick();
			}
		}
		
		if(HAL_GPIO_ReadPin(GPIOB,B3_Pin) == GPIO_PIN_RESET){
			if(B3_lock == 0){
				B3_lock = 1;
				B3_t = HAL_GetTick();
			}
		}
		else{
			if(B3_lock){
				uint32_t dur = HAL_GetTick() - B3_t;
				if(dur >= 100 && dur < 1000){
					if(current_ui == dataf_t)ForCFlag = !ForCFlag;
					if(current_ui == para_t)csChangeFlag = 1;
				}
				else if(dur >= 1000)if(current_ui == recd_t)NDA = 0,NDB = 0,NHA = 0,NHB = 0;
				
				B3_lock = 0;
			}
		}
		
		if(HAL_GPIO_ReadPin(GPIOB,B2_Pin) == GPIO_PIN_RESET && current_ui == para_t){
			if(B2_lock == 0 && (HAL_GetTick() - B2_t) > 100){
				lFlag = 1;
				B2_lock = 1;
			}
			else{
				B2_lock = 0;
				B2_t = HAL_GetTick();
			}
		}
		
		if(HAL_GPIO_ReadPin(GPIOB,B1_Pin) == GPIO_PIN_RESET && current_ui == para_t){
			if(B1_lock == 0 && (HAL_GetTick() - B1_t) > 100){
				pFlag = 1;
				B1_lock = 1;
			}
			else{
				B1_lock = 0;
				B1_t = HAL_GetTick();
			}
		}
		
}

void flag(void){
		if(uiChangeFlag){
			LCD_Clear(Black);
			current_ui = (ui_state)((int)(current_ui + 1) % 3);
			uiChangeFlag = 0;
		}
		if(csChangeFlag){
			current_cs = (cs_state)((int)(current_cs + 1) % 3);
			csChangeFlag = 0;
		}
		
		if(pFlag){
			switch(current_cs){
				case PD_t:
					if(PD+100<=1000){
						PD += 100;
					}
					break;
				case PH_t:
					if(PH+100<=10000){
						PH += 100;
					}
					break;
				case PX_t:
					if(PX+100<=1000){
						PX += 100;
					}
					break;
			}
			pFlag = 0;
		}
		if(lFlag){
			switch(current_cs){
				case PD_t:
					if(PD-100>=100){
						PD -= 100;
					}
					break;
				case PH_t:
					if(PH-100>=1000){
						PH -= 100;
					}
					break;
				case PX_t:
					if(PX-100 >= -1000){
						PX -= 100;
					}
					break;
			}	
			lFlag = 0;
		}
	
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim){
	if(htim == &htim2){
		if(htim -> Channel == HAL_TIM_ACTIVE_CHANNEL_1){
			if(!capFlagA){
				aVal1 = HAL_TIM_ReadCapturedValue(&htim2,TIM_CHANNEL_1);
				capFlagA = 1;
			}
			else if(capFlagA){
				aVal2 = HAL_TIM_ReadCapturedValue(&htim2,TIM_CHANNEL_1);
				if((aVal2 - aVal1)){
					aDiff = aVal2 - aVal1;
					aFre = 1000000/aDiff;
					aF = aFre + PX; 
				}
				capFlagA = 0;
			}
		}
	}
	
	if(htim == &htim16){
		if(htim -> Channel == HAL_TIM_ACTIVE_CHANNEL_1){
			if(!capFlagB){
				bVal1 = HAL_TIM_ReadCapturedValue(&htim16,TIM_CHANNEL_1);
				capFlagB = 1;
			}
			else if(capFlagB){
				bVal2 = HAL_TIM_ReadCapturedValue(&htim16,TIM_CHANNEL_1);
				if((bVal2 > bVal1)){
					bDiff = bVal2 - bVal1;
					bFre = 1000000/bDiff;
					bF = bFre;
				}
				else if((bVal2 < bVal1)){
					bDiff = 65535 - bVal1 + bVal2 + 1;
					bFre = 1000000/bDiff;
					bF = bFre;
				}
				capFlagB = 0;
			}
		}
	}
}

void Hz2KHz(void){
	if(aF >= 1000){
		aF_i = aF / 1000;
		aF_t = (aF/10) % 100;
		aF_i_i = aF_i / 10;
		aF_i_t = aF_i % 10;
		aF_t_i = aF_t / 10;
		aF_t_t = aF_t % 10;
	}
	
	if(bF >= 1000){
		bF_i = bF / 1000;
		bF_t = (bF/10) % 100;
		bF_i_i = bF_i / 10;
		bF_i_t = bF_i % 10;
		bF_t_i = bF_t / 10;
		bF_t_t = bF_t % 10;
	}
}

void F2C(void){
	aC = 1000000.0f/(float)aF;
	bC = 1000000.0f/(float)bF;
	if(aC >= 1000){
		aC_i = aC / 1000;
		aC_t = (aC/10) % 100;
		aC_t_i = aC_t / 10;
		aC_t_t = aC_t % 10;
	}
	if(bC >= 1000){
		bC_i = bC / 1000;
		bC_t = (bC/10) % 100;
		bC_t_i = bC_t / 10;
		bC_t_t = bC_t % 10;
	}
}

void scanPH(void){
	if(aFre > PH && bFre < PH)L2 = 1;
	if(bFre > PH && aFre < PH)L3 = 1;
	if(bFre > PH && aFre > PH)L2 = 1,L3 = 1;
	if(aFre > PH && scanFlagA == 0){
		NHA++;
		scanFlagA = 1;
	}
	if(aFre < PH && scanFlagA == 1){
		scanFlagA = 0;
	}
	
	if(bFre > PH && scanFlagB == 0){
		NHB++;
		scanFlagB = 1;
	}
	if(bFre < PH && scanFlagB == 1){
		scanFlagB = 0;
	}
}

void scanPD(void){
	if(NDA >= 3 || NDB >= 3)L8 = 1;
	if(!firstFlag){
		lastA = aF,lastB = bF;
		firstFlag = 1;
	}
	if(timeFlag){
		if(abs(aF - lastA) > PD){
			NDA++;
		}
		if(abs(bF - lastB) > PD){
			NDB++;
		}
		lastA = aF;
		lastB = bF;
		timeFlag = 0;
	}
}

//LED控制
void BriLED(uint16_t GPIO_Pin){
	HAL_GPIO_WritePin(GPIOC,GPIO_PIN_All,GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOC,GPIO_Pin,GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOD,LED_Pin,GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOD,LED_Pin,GPIO_PIN_RESET);
	LED = 0;
}

void scanLED(void){
	if(L1){
		LED |= L1_Pin;
	}
	if(L2){
		LED |= L2_Pin;
	}
	if(L3){
		LED |= L3_Pin;
	}
	if(L8){
		LED |= L8_Pin;
	}
	L1 = 0,L2 = 0,L3 = 0,L8 = 0;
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
