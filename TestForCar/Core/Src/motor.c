#include "motor.h"
#include "gpio.h"
#include "pid.h"
#include "tim.h"

// extern int16_t Speed_Left;
// extern int16_t Speed_Right;
//
// extern PID_TypeDef leftMotor;
// extern PID_TypeDef rightMotor;

void Left_Forward_pinState(void) {
    HAL_GPIO_WritePin(GPIOA,AIN1_Pin,GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOA,AIN2_Pin,GPIO_PIN_RESET);
}

void Left_Backward_pinState(void) {
    HAL_GPIO_WritePin(GPIOA,AIN1_Pin,GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA,AIN2_Pin,GPIO_PIN_SET);
}

void Right_Forward_pinState(void) {
    HAL_GPIO_WritePin(GPIOB,BIN1_Pin,GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB,BIN2_Pin,GPIO_PIN_RESET);
}

void Right_Backward_pinState(void) {
    HAL_GPIO_WritePin(GPIOB,BIN1_Pin,GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB,BIN2_Pin,GPIO_PIN_SET);
}

void Left_Stop_pinState(void) {
    HAL_GPIO_WritePin(GPIOA,AIN1_Pin,GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOA,AIN2_Pin,GPIO_PIN_SET);
}

void Right_Stop_pinState(void) {
    HAL_GPIO_WritePin(GPIOB,BIN1_Pin,GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB,BIN2_Pin,GPIO_PIN_SET);
}




