/*
* pid.h
 *
 *  Created on: 2026年1月7日
 *      Author: Gemini Enterprise
 */

#ifndef __PID_H
#define __PID_H

#include <stdint.h>

/* PID 模式选择 (可选，根据需要扩展) */
typedef enum {
    PID_POSITION = 0, // 位置式 PID (默认)
    PID_DELTA         // 增量式 PID (可选实现)
} PID_Mode_TypeDef;

/* PID 对象结构体 */
typedef struct {
    /* 参数区域 (初始化需设置) */
    float Kp;           // 比例系数
    float Ki;           // 积分系数
    float Kd;           // 微分系数

    float MaxOut;       // 最大输出限幅
    float IntegralLimit;// 积分限幅 (抗积分饱和)
    float DeadBand;     // 死区 (误差在该范围内不调节)

    /* 运行时变量 (无需手动设置) */
    float Target;       // 目标值
    float Actual;       // 实际值
    float Error;        // 当前误差
    float LastError;    // 上一次误差
    float PrevError;    // 上上次误差 (仅增量式需要)
    float Integral;     // 积分累计值
    float Output;       // 计算输出值

} PID_TypeDef;

/* 函数声明 */
void PID_Init(PID_TypeDef *pid, float kp, float ki, float kd, float max_out, float int_limit);
void PID_Reset(PID_TypeDef *pid);
void PID_SetTarget(PID_TypeDef *pid, float target);
float PID_Compute(PID_TypeDef *pid, float actual_val);

#endif /* __PID_H */
