//
// Created by CaoWeHuang on 2025/10/25.
//
#include "simple_pid.h"

/**
 * @brief 初始化PID控制器
 */
void PID_Init(SimplePID* pid, float Kp, float Ki, float Kd, float output_limit) {
    pid->Kp = Kp;
    pid->Ki = Ki;
    pid->Kd = Kd;
    pid->output_limit = output_limit;
    pid->integral_limit = 2000;
    PID_Reset(pid);
}

/**
 * @brief 重置PID控制器
 */
void PID_Reset(SimplePID* pid) {
    pid->integral = 0;
    pid->prev_error = 0;
    pid->prev_time = HAL_GetTick();
}

/**
 * @brief PID计算函数
 */
float PID_Compute(SimplePID* pid, float setpoint, float measurement) {
    uint32_t current_time = HAL_GetTick();
    float dt = (current_time - pid->prev_time) / 1000.0f; // 转换为秒

    // 防止除零和异常时间
    if (dt <= 0 || dt > 1.0f) {
        dt = 0.01f; // 如果时间异常，使用10ms作为默认
    }

    float error = setpoint - measurement;

    // 比例项
    float proportional = pid->Kp * error;

    // 积分项 - 添加积分限幅
    pid->integral += error * dt;

    // 限制积分项
    if (pid->integral > pid->integral_limit) {
        pid->integral = pid->integral_limit;
    } else if (pid->integral < -pid->integral_limit) {
        pid->integral = -pid->integral_limit;
    }

    float integral = pid->Ki * pid->integral;

    // 微分项 - 使用测量值微分，减少设定值变化的冲击
    float derivative = 0.0f;
    if (dt > 0) {
        derivative = pid->Kd * (pid->prev_error - error) / dt;
    }

    // 计算输出
    float output = proportional + integral + derivative;

    // 输出限制
    if (output > pid->output_limit) {
        output = pid->output_limit;
        // 抗积分饱和：如果输出饱和且误差方向相同，停止积分
        if (error * integral > 0) {
            pid->integral -= error * dt;
        }
    } else if (output < -pid->output_limit) {
        output = -pid->output_limit;
        if (error * integral > 0) {
            pid->integral -= error * dt;
        }
    }

    // 更新状态
    pid->prev_error = error;
    pid->prev_time = current_time;

    return output;
}