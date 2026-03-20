/*
 * pid.c
 *
 *  Created on: 2026年1月7日
 *      Author: Gemini Enterprise
 */

#include "pid.h"
#include <math.h> // 用于 fabs

/**
  * @brief  初始化 PID 结构体参数
  * @param  pid: PID 结构体指针
  * @param  kp, ki, kd: PID 系数
  * @param  max_out: 输出限幅 (例如 PWM 占空比最大值 1000)
  * @param  int_limit: 积分限幅 (防止积分过大)
  * @retval None
  */
void PID_Init(PID_TypeDef *pid, float kp, float ki, float kd, float max_out, float int_limit)
{
    pid->Kp = kp;
    pid->Ki = ki;
    pid->Kd = kd;
    pid->MaxOut = max_out;
    pid->IntegralLimit = int_limit;
    pid->DeadBand = 0.0f; // 默认无死区，如需设置可单独修改

    PID_Reset(pid);
}

/**
  * @brief  复位 PID 运行数据 (换向或停机时使用)
  * @param  pid: PID 结构体指针
  * @retval None
  */
void PID_Reset(PID_TypeDef *pid)
{
    pid->Target = 0.0f;
    pid->Actual = 0.0f;
    pid->Error = 0.0f;
    pid->LastError = 0.0f;
    pid->PrevError = 0.0f;
    pid->Integral = 0.0f;
    pid->Output = 0.0f;
}

/**
  * @brief  设置目标值
  * @param  pid: PID 结构体指针
  * @param  target: 目标值 (如目标转速或位置)
  * @retval None
  */
void PID_SetTarget(PID_TypeDef *pid, float target)
{
    pid->Target = target;
}

/**
  * @brief  执行一次 PID 计算 (位置式)
  * @param  pid: PID 结构体指针
  * @param  actual_val: 当前反馈值 (如编码器测得的速度)
  * @retval 计算后的输出值
  */
float PID_Compute(PID_TypeDef *pid, float actual_val)
{
    pid->Actual = actual_val;
    pid->Error = pid->Target - pid->Actual;

    /* 1. 死区处理 (可选: 误差很小时忽略，避免电机抖动) */
    if (fabs(pid->Error) < pid->DeadBand) {
        pid->Error = 0.0f;
        // 注意：此处若直接返回可能有突变，通常仅将误差置0继续计算
    }

    /* 2. 积分计算与限幅 (抗积分饱和) */
    pid->Integral += pid->Error;

    if (pid->Integral > pid->IntegralLimit) {
        pid->Integral = pid->IntegralLimit;
    } else if (pid->Integral < -pid->IntegralLimit) {
        pid->Integral = -pid->IntegralLimit;
    }

    /* 3. PID 公式: Output = Kp*E + Ki*SumE + Kd*(E - LastE) */
    pid->Output = pid->Kp * pid->Error +
                  pid->Ki * pid->Integral +
                  pid->Kd * (pid->Error - pid->LastError);

    /* 4. 更新误差 */
    pid->LastError = pid->Error;

    /* 5. 输出限幅 */
    if (pid->Output > pid->MaxOut) {
        pid->Output = pid->MaxOut;
    } else if (pid->Output < -pid->MaxOut) {
        pid->Output = -pid->MaxOut;
    }

    return pid->Output;
}

