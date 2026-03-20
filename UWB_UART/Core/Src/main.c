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
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define UART_RX_BUFFER_SIZE 512
#define UWB_DATA_MAX_LEN 300
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
// UWB全局变量
float A0 = 0.0f, A1 = 0.0f, A2 = 0.0f, A3 = 0.0f;
volatile uint8_t uwb_data_ready = 0;

// UART接收缓冲区
volatile uint8_t uart_rx_buffer[UART_RX_BUFFER_SIZE];
volatile uint16_t uart_rx_index = 0;
volatile uint8_t uart_receiving = 0;

// 临时数据缓冲区用于解析
char uwb_data_buffer[UWB_DATA_MAX_LEN];

// 调试计数器
uint32_t packet_count = 0;
uint32_t parse_error_count = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void UART2_StartReceive(void);
void ParseUWBData(char* data_str);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// 重写printf函数，使用USART3输出调试信息
#ifdef __GNUC__
  #define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
  #define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif

PUTCHAR_PROTOTYPE
{
    HAL_UART_Transmit(&huart3, (uint8_t *)&ch, 1, 0xFFFF);
    return ch;
}

// 根据UWB发送代码格式重写的解析函数
// 发送格式: "mi,%.3f,%s,%s,%s,%s,%s,%s,%s,%s,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,T%d\r\n"
// 字段说明:
// 1. "mi" - 固定字符串
// 2. %.3f - 浮点数 (如42.222)
// 3-10. 8个字符串字段 (其中3-6是距离值，7-10是"null")
// 11-22. 12个浮点数字段
// 23. T%d - T加一个整数
void ParseUWBData(char* data_str)
{
    // 临时变量存储所有字段
    float field2;  // 第二个字段
    char dist1[20], dist2[20], dist3[20], dist4[20];
    char null1[20], null2[20], null3[20], null4[20];  // 第7-10个字段
    float fields[12];  // 第11-22个浮点数字段
    int t_value;       // T后面的数字
    
    // 清空临时缓冲区
    memset(dist1, 0, sizeof(dist1));
    memset(dist2, 0, sizeof(dist2));
    memset(dist3, 0, sizeof(dist3));
    memset(dist4, 0, sizeof(dist4));
    memset(null1, 0, sizeof(null1));
    memset(null2, 0, sizeof(null2));
    memset(null3, 0, sizeof(null3));
    memset(null4, 0, sizeof(null4));
    
    // 使用sscanf按照精确的格式解析
    int parse_result = sscanf(data_str,
        "mi,%f,%19[^,],%19[^,],%19[^,],%19[^,],%19[^,],%19[^,],%19[^,],%19[^,],%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,T%d",
        &field2,
        dist1, dist2, dist3, dist4,
        null1, null2, null3, null4,
        &fields[0], &fields[1], &fields[2], &fields[3],
        &fields[4], &fields[5], &fields[6], &fields[7],
        &fields[8], &fields[9], &fields[10], &fields[11],
        &t_value);
    
    // 检查解析结果
    // 我们需要至少解析出前6个字段（mi + 浮点数 + 4个距离值）
    if(parse_result >= 6) {  // 至少解析了mi, field2, 和4个距离值
        // 将字符串距离值转换为浮点数
        A0 = atof(dist1);
        A1 = atof(dist2);
        A2 = atof(dist3);
        A3 = atof(dist4);
        
        uwb_data_ready = 1;
        packet_count++;
        
        // 调试输出
        printf("Parse OK: A0=%.3f, A1=%.3f, A2=%.3f, A3=%.3f (T%d)\r\n", 
               A0, A1, A2, A3, t_value);
    } 
    else {
        // 解析失败，尝试备选方法
        parse_error_count++;
        
        // 备选方法：手动解析
        char* ptr = data_str;
        int field_num = 0;
        char temp_field[50];
        
        // 跳过"mi,"
        if(strncmp(ptr, "mi,", 3) == 0) {
            ptr += 3;
            field_num = 2; // 我们已经跳过了"mi"，现在从第二个字段开始
            
            while(*ptr && field_num <= 6) { // 只需要前6个字段
                char* comma = strchr(ptr, ',');
                if(comma) {
                    int len = comma - ptr;
                    if(len > 0 && len < 50) {
                        strncpy(temp_field, ptr, len);
                        temp_field[len] = '\0';
                        
                        switch(field_num) {
                            case 2: // 跳过第二个字段
                                break;
                            case 3: // 第一个距离
                                A0 = atof(temp_field);
                                break;
                            case 4: // 第二个距离
                                A1 = atof(temp_field);
                                break;
                            case 5: // 第三个距离
                                A2 = atof(temp_field);
                                break;
                            case 6: // 第四个距离
                                A3 = atof(temp_field);
                                uwb_data_ready = 1;
                                packet_count++;
                                printf("Alt parse: A0=%.3f, A1=%.3f, A2=%.3f, A3=%.3f\r\n",
                                       A0, A1, A2, A3);
                                return;
                                break;
                        }
                    }
                    ptr = comma + 1;
                } else {
                    // 最后一个字段
                    if(field_num == 6) {
                        A3 = atof(ptr);
                        uwb_data_ready = 1;
                        packet_count++;
                        printf("Alt parse (last): A0=%.3f, A1=%.3f, A2=%.3f, A3=%.3f\r\n",
                               A0, A1, A2, A3);
                    }
                    break;
                }
                field_num++;
            }
        } else {
            printf("Invalid format - not starting with 'mi,'\r\n");
        }
    }
}

// 更简单的解析函数（如果需要）
void ParseUWBData_Simple(char* data_str)
{
    // 检查是否以"mi,"开头
    if(strncmp(data_str, "mi,", 3) != 0) {
        return;
    }
    
    // 找到各个逗号的位置
    char* comma_positions[7]; // 我们需要前7个逗号的位置
    char* ptr = data_str;
    int comma_count = 0;
    
    // 记录前7个逗号的位置
    while(*ptr && comma_count < 7) {
        if(*ptr == ',') {
            comma_positions[comma_count] = ptr;
            comma_count++;
        }
        ptr++;
    }
    
    if(comma_count < 6) { // 至少需要6个逗号
        printf("Not enough commas: %d\r\n", comma_count);
        return;
    }
    
    // 提取第3-6个字段（距离值）
    // 字段索引：0=mi, 1=42.222, 2=0.47, 3=0.59, 4=0.81, 5=0.75
    
    // 第三个字段（0.47）
    char* start = comma_positions[1] + 1; // 第二个逗号后面
    char* end = comma_positions[2];       // 第三个逗号前面
    int len = end - start;
    if(len > 0 && len < 20) {
        char temp[20] = {0};
        strncpy(temp, start, len);
        A0 = atof(temp);
    }
    
    // 第四个字段（0.59）
    start = comma_positions[2] + 1;
    end = comma_positions[3];
    len = end - start;
    if(len > 0 && len < 20) {
        char temp[20] = {0};
        strncpy(temp, start, len);
        A1 = atof(temp);
    }
    
    // 第五个字段（0.81）
    start = comma_positions[3] + 1;
    end = comma_positions[4];
    len = end - start;
    if(len > 0 && len < 20) {
        char temp[20] = {0};
        strncpy(temp, start, len);
        A2 = atof(temp);
    }
    
    // 第六个字段（0.75）
    start = comma_positions[4] + 1;
    end = comma_positions[5];
    len = end - start;
    if(len > 0 && len < 20) {
        char temp[20] = {0};
        strncpy(temp, start, len);
        A3 = atof(temp);
    }
    
    uwb_data_ready = 1;
    packet_count++;
    
    printf("Simple parse: A0=%.3f, A1=%.3f, A2=%.3f, A3=%.3f\r\n", A0, A1, A2, A3);
}

// USART2接收完成回调函数
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART2) {
        static uint8_t rx_byte;
        
        // 读取接收到的字节
        rx_byte = uart_rx_buffer[0];
        
        // 检测帧开始（"mi"开头）
        if (!uart_receiving) {
            if (rx_byte == 'm') {
                uart_receiving = 1;
                uart_rx_index = 0;
                uart_rx_buffer[uart_rx_index++] = rx_byte;
								printf("mi");
            }
        } 
        // 正在接收数据
        else if (uart_receiving) {
            // 检查缓冲区溢出
            if (uart_rx_index >= UART_RX_BUFFER_SIZE - 1) {
                uart_receiving = 0;
                uart_rx_index = 0;
                printf("Buffer overflow!\r\n");
            } 
            else {
                uart_rx_buffer[uart_rx_index++] = rx_byte;
                
                // 检测帧结束（换行符或回车符）
                if (rx_byte == '\n' || rx_byte == '\r') {
                    // 如果收到\r，还需要等待\n
                    if(rx_byte == '\r') {
                        // 继续接收下一个字符
                    } else if(rx_byte == '\n') {
                        // 完整的帧接收完成
                        uart_rx_buffer[uart_rx_index] = '\0'; // 添加字符串结束符
                        
                        // 检查数据长度
                        if (uart_rx_index >= 10) { // 最小有效数据长度
                            // 复制到非volatile缓冲区
                            int copy_len = uart_rx_index < UWB_DATA_MAX_LEN ? uart_rx_index : UWB_DATA_MAX_LEN - 1;
                            memcpy(uwb_data_buffer, (char*)uart_rx_buffer, copy_len);
                            uwb_data_buffer[copy_len] = '\0';
                            
                            // 检查是否以"T0"结尾（在换行符之前）
                            // 查找"T"字符
                            char* t_pos = strrchr(uwb_data_buffer, 'T');
                            if(t_pos != NULL) {
                                // 使用ParseUWBData_Simple进行解析
                                ParseUWBData_Simple(uwb_data_buffer);
                            } else {
                                printf("No 'T' found in data\r\n");
                            }
                        }
                        
                        // 重置接收状态
                        uart_receiving = 0;
                        uart_rx_index = 0;
                    }
                }
            }
        }
        
        // 重新启动接收中断（接收下一个字节）
        HAL_UART_Receive_IT(&huart2, (uint8_t*)&uart_rx_buffer[0], 1);
    }
}

// 启动USART2接收
void UART2_StartReceive(void)
{
    // 启动中断接收（单字节模式）
    HAL_UART_Receive_IT(&huart2, (uint8_t*)&uart_rx_buffer[0], 1);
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
  MX_USART2_UART_Init();
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */
  
  // 启动UART2接收
  UART2_StartReceive();
  
  // 发送开始消息（通过USART3）
  printf("UWB Receiver Started\r\n");
  printf("Format: mi,XXXX.XXX,Dist1,Dist2,Dist3,Dist4,...\r\n");
  printf("Waiting for UWB data...\r\n");
  
  // 主循环计数器
  uint32_t loop_counter = 0;
  uint32_t last_print_time = 0;
  uint32_t last_packet_count = 0;
  
  // 测试数据解析
  char test_data[] = "mi,42.222,0.47,0.59,0.81,0.75,null,null,null,null,-0.163,-0.225,9.551,0.000,0.003,-0.002,8.850,33.600,-48.600,1.411,-1.614,-13.914,T0\r\n";
  printf("Testing parser with sample data...\r\n");
  ParseUWBData_Simple(test_data);
  
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
    
    /* USER CODE BEGIN 3 */
    
    // 检查是否有新的UWB数据
    if (uwb_data_ready) {
        uwb_data_ready = 0; // 清除标志
        
        // 可以在这里添加其他处理逻辑
    }
    
    loop_counter++;
    
    // 每隔2秒打印状态信息
    if (HAL_GetTick() - last_print_time > 2000) {
        if(packet_count > last_packet_count) {
            printf("Packets: %lu, Errors: %lu, Loop: %lu\r\n", 
                   packet_count, parse_error_count, loop_counter);
            last_packet_count = packet_count;
        }
        last_print_time = HAL_GetTick();
    }
    
    HAL_Delay(1); // 1ms延时
    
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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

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
  * where the assert_param error has occurred.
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