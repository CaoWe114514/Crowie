//
// Created by CaoWeHuang on 2025/10/25.
//

#ifndef TEST_3_SIMPLE_PID_H
#define TEST_3_SIMPLE_PID_H

#include "main.h"

typedef struct {
    float Kp, Ki, Kd;           // PID参数
    float integral;             // 积分项
    float prev_error;           // 上一次误差
    uint32_t prev_time;         // 上一次时间戳
    float output_limit;         // 输出限制
    float integral_limit;       // 新增：积分限制
} SimplePID;

// 函数声明
void PID_Init(SimplePID* pid, float Kp, float Ki, float Kd, float output_limit);
float PID_Compute(SimplePID* pid, float setpoint, float measurement);
void PID_Reset(SimplePID* pid);

#endif