#include "pid.h"

void PID_Init(PID_Config *pid, float kp, float ki, float kd, float limit) {
    pid->Kp = kp;
    pid->Ki = ki;
    pid->Kd = kd;
    pid->output_limit = limit;
    pid->integral_limit = limit / 2.0f; // 经验值，积分限幅通常小一点
    pid->dead_zone = 10; // 允许5个像素的误差，避免舵机在中心疯狂抽搐

    pid->last_error = 0;
    pid->integral = 0;
}

int16_t PID_Calculate(PID_Config *pid, int16_t error) {
    float p_out, i_out, d_out, total_out;

    pid->current_error = (float)error;

    // 1. 死区处理：如果误差非常小，直接停车，防止震荡
    if (pid->current_error > -pid->dead_zone && pid->current_error < pid->dead_zone) {
        pid->current_error = 0;
        pid->last_error = 0; // 重置微分
        pid->integral = 0;   // 清除积分(可选)
        return 0;            // 输出0表示 PWM = 1500 (停止)
    }

    // 2. 比例项 (P)
    p_out = pid->Kp * pid->current_error;

    // 3. 积分项 (I)
    pid->integral += pid->current_error;
    // 积分限幅
    if (pid->integral > pid->integral_limit) pid->integral = pid->integral_limit;
    if (pid->integral < -pid->integral_limit) pid->integral = -pid->integral_limit;
    i_out = pid->Ki * pid->integral;

    // 4. 微分项 (D)
    d_out = pid->Kd * (pid->current_error - pid->last_error);

    // 5. 总输出
    total_out = p_out + i_out + d_out;

    // 6. 总输出限幅
    if (total_out > pid->output_limit) total_out = pid->output_limit;
    if (total_out < -pid->output_limit) total_out = -pid->output_limit;

    // 更新历史误差
    pid->last_error = pid->current_error;

    return (int16_t)total_out;
}
