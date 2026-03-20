/**
  ******************************************************************************
  * @file           : motor_usage_example.c
  * @brief          : Motor driver usage example in FreeRTOS
  *                   电机驱动使用示例 (FreeRTOS 环境)
  ******************************************************************************
  * @note
  * 此文件展示了如何使用封装后的电机驱动模块
  * 移植到新项目时，只需修改 motor_config.h 中的硬件配置即可
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "motor_control.h"
#include "motor_driver.h"
#include "motor_config.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cmsis_os.h"

/* Private typedef -----------------------------------------------------------*/

/**
  * @brief  电机控制任务参数
  */
typedef struct {
    Motor_Control_TypeDef *MotorControl;
    const char *Name;
    osThreadId_t TaskHandle;
} Motor_TaskContext_TypeDef;

/* Private variables ---------------------------------------------------------*/

/* 电机控制对象 */
static Motor_Control_TypeDef g_MotorLeft;
static Motor_Control_TypeDef g_MotorRight;

/* 任务句柄 */
static osThreadId_t g_LeftMotorTaskHandle;
static osThreadId_t g_RightMotorTaskHandle;

/* 任务上下文 */
static Motor_TaskContext_TypeDef g_LeftMotorContext = {
    .MotorControl = &g_MotorLeft,
    .Name = "LeftMotorTask"
};

static Motor_TaskContext_TypeDef g_RightMotorContext = {
    .MotorControl = &g_MotorRight,
    .Name = "RightMotorTask"
};

/* 目标速度 (可由外部设置) */
static volatile float g_TargetSpeed_Left = 0.0f;
static volatile float g_TargetSpeed_Right = 0.0f;

/* Private function prototypes -----------------------------------------------*/

static void Motor_ControlTask(void *argument);
static void Motor_AppInit(void);

/* Exported functions --------------------------------------------------------*/

/**
  * @brief  电机控制初始化 (在 FreeRTOS 启动前调用)
  * @note   在 MX_FREERTOS_Init() 中调用此函数
  */
void Motor_AppInit(void)
{
    HAL_StatusTypeDef status;

    /* 初始化左轮电机控制 */
    status = Motor_ControlInit(&g_MotorLeft, MOTOR_CHANNEL_LEFT);
    if (status != HAL_OK) {
        /* 初始化失败处理 */
#if MOTOR_DEBUG_ENABLE
        MOTOR_DEBUG_PRINTF("[App] Left motor init failed: %d\r\n", status);
#endif
    }

    /* 初始化右轮电机控制 */
    status = Motor_ControlInit(&g_MotorRight, MOTOR_CHANNEL_RIGHT);
    if (status != HAL_OK) {
#if MOTOR_DEBUG_ENABLE
        MOTOR_DEBUG_PRINTF("[App] Right motor init failed: %d\r\n", status);
#endif
    }

    /* 设置 PID 参数 (可根据需要调整) */
    Motor_ControlSetPID(&g_MotorLeft, 2.0f, 0.1f, 0.05f);
    Motor_ControlSetPID(&g_MotorRight, 2.0f, 0.1f, 0.05f);

    /* 使能电机控制 */
    Motor_ControlEnable(&g_MotorLeft);
    Motor_ControlEnable(&g_MotorRight);

#if MOTOR_DEBUG_ENABLE
    MOTOR_DEBUG_PRINTF("[App] Motor control initialized\r\n");
#endif
}

/**
  * @brief  创建电机控制任务 (在 FreeRTOS 启动后调用)
  * @note   在 MX_FREERTOS_Init() 的线程创建部分调用
  */
void Motor_CreateTasks(void)
{
    const osThreadAttr_t motor_task_attributes = {
        .name = "MotorTask",
        .stack_size = 256 * 4,
        .priority = (osPriority_t)osPriorityHigh,
    };

    /* 创建左轮控制任务 */
    g_LeftMotorTaskHandle = osThreadNew(Motor_ControlTask, &g_LeftMotorContext, &motor_task_attributes);

    /* 创建右轮控制任务 (也可合并为一个任务) */
    g_RightMotorTaskHandle = osThreadNew(Motor_ControlTask, &g_RightMotorContext, &motor_task_attributes);
}

/**
  * @brief  设置目标速度 (外部接口)
  * @param  speed_left: 左轮目标速度
  * @param  speed_right: 右轮目标速度
  */
void Motor_SetTargetSpeed(float speed_left, float speed_right)
{
    g_TargetSpeed_Left = speed_left;
    g_TargetSpeed_Right = speed_right;

    Motor_ControlSetSpeed(&g_MotorLeft, speed_left);
    Motor_ControlSetSpeed(&g_MotorRight, speed_right);
}

/**
  * @brief  停止所有电机
  */
void Motor_StopAll(void)
{
    Motor_ControlStop(&g_MotorLeft);
    Motor_ControlStop(&g_MotorRight);
}

/**
  * @brief  禁能所有电机
  */
void Motor_DisableAll(void)
{
    Motor_ControlDisable(&g_MotorLeft);
    Motor_ControlDisable(&g_MotorRight);
}

/**
  * @brief  使能所有电机
  */
void Motor_EnableAll(void)
{
    Motor_ControlEnable(&g_MotorLeft);
    Motor_ControlEnable(&g_MotorRight);
}

/* Private functions ---------------------------------------------------------*/

/**
  * @brief  电机控制任务 (每个电机独立任务)
  * @param  argument: 任务参数 (Motor_TaskContext_TypeDef 指针)
  */
static void Motor_ControlTask(void *argument)
{
    Motor_TaskContext_TypeDef *context = (Motor_TaskContext_TypeDef*)argument;
    Motor_Control_TypeDef *motor = context->MotorControl;

    TickType_t xLastWakeTime;
    const TickType_t xFrequency = pdMS_TO_TICKS(MOTOR_CONTROL_PERIOD_MS);

    xLastWakeTime = xTaskGetTickCount();

#if MOTOR_DEBUG_ENABLE
    MOTOR_DEBUG_PRINTF("[Task] %s started\r\n", context->Name);
#endif

    for (;;) {
        /* 执行控制循环 */
        if (Motor_ControlLoop(motor) != HAL_OK) {
            /* 控制失败处理 */
#if MOTOR_DEBUG_ENABLE
            MOTOR_DEBUG_PRINTF("[Task] %s control loop failed\r\n", context->Name);
#endif
        }

        /* 绝对延时，保证固定控制频率 */
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}

/* 替代方案：单任务控制双电机版本 */
#if 0
/**
  * @brief  单任务控制双电机 (推荐，节省资源)
  * @param  argument: 未使用
  */
static void Motor_DualControlTask(void *argument)
{
    TickType_t xLastWakeTime;
    const TickType_t xFrequency = pdMS_TO_TICKS(MOTOR_CONTROL_PERIOD_MS);

    xLastWakeTime = xTaskGetTickCount();

    for (;;) {
        /* 同时控制左右电机 */
        Motor_ControlLoop(&g_MotorLeft);
        Motor_ControlLoop(&g_MotorRight);

        /* 绝对延时 */
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}
#endif
