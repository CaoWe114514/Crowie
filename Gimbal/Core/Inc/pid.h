#ifndef __PID_H
#define __PID_H

#include <stdint.h>

typedef struct {
    float Kp;           // 比例系数
    float Ki;           // 积分系数
    float Kd;           // 微分系数

    float current_error; // 当前误差
    float last_error;    // 上一次误差
    float integral;      // 积分累计值

    float output_limit;  // 输出限幅 (例如 500，对应PWM 1500 +/- 500)
    float integral_limit;// 积分限幅

    int   dead_zone;     // 死区 (像素)，误差在此范围内视为0，防止抖动
} PID_Config;

void PID_Init(PID_Config *pid, float kp, float ki, float kd, float limit);
int16_t PID_Calculate(PID_Config *pid, int16_t error);

#endif
