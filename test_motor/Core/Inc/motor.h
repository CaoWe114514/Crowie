#ifndef TEST_MOTOR_MOTOR_H
#define TEST_MOTOR_MOTOR_H

#include "main.h"

void motor_Init(void);
void motor_Set(uint8_t Dirt,int16_t Speed);
int16_t Read_Encoder(uint8_t EncoderX);


#endif //TEST_MOTOR_MOTOR_H
