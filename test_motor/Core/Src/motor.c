#include "motor.h"
#include "tim.h"

void motor_Init(void){

    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);

    HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);

}

void motor_Set(uint8_t Dirt,int16_t Speed){

    if(Dirt == 0 && Speed >= 0){
        HAL_GPIO_WritePin(GPIOB,AIN1_Pin,GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOB,AIN2_Pin,GPIO_PIN_RESET);
        __HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_1,Speed);
    }
    if(Dirt == 0 && Speed < 0){
        Speed = -Speed;
        HAL_GPIO_WritePin(GPIOB,AIN1_Pin,GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB,AIN2_Pin,GPIO_PIN_SET);
        __HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_1,Speed);
    }

    if(Dirt == 1 && Speed >= 0){
        HAL_GPIO_WritePin(GPIOB,BIN1_Pin,GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOB,BIN2_Pin,GPIO_PIN_RESET);
        __HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_2,Speed);
    }
    if(Dirt == 1 && Speed < 0){
        Speed = -Speed;
        HAL_GPIO_WritePin(GPIOB,BIN1_Pin,GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB,BIN2_Pin,GPIO_PIN_SET);
        __HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_2,Speed);
    }

}

int16_t Read_Encoder(uint8_t EncoderX){
    int16_t ret = 0;

    if(EncoderX == 0){
        ret = __HAL_TIM_GET_COUNTER(&htim1);
        __HAL_TIM_SET_COUNTER(&htim1,0);
    }

    if(EncoderX == 1){
        ret = __HAL_TIM_GET_COUNTER(&htim2);
        __HAL_TIM_SET_COUNTER(&htim2,0);
    }

    return ret;
}





