#ifndef __MOTOR_FREERTOS_H
#define __MOTOR_FREERTOS_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32u5xx_hal.h"

/* 引脚定义 - 严格对应你的接线（PA4-PA7） */
#define MOTOR_IN1_Pin         GPIO_PIN_4    // PA4 -> 电机IN1
#define MOTOR_IN1_GPIO_Port   GPIOA
#define MOTOR_IN2_Pin         GPIO_PIN_5    // PA5 -> 电机IN2
#define MOTOR_IN2_GPIO_Port   GPIOA
#define MOTOR_IN3_Pin         GPIO_PIN_6    // PA6 -> 电机IN3
#define MOTOR_IN3_GPIO_Port   GPIOA
#define MOTOR_IN4_Pin         GPIO_PIN_7    // PA7 -> 电机IN4
#define MOTOR_IN4_GPIO_Port   GPIOA

/* 电机参数（28BYJ-48 专用） */
#define MOTOR_STEPS_PER_REV   4096          // 28BYJ-48 一圈总步数（减速比64）
#define MOTOR_DEFAULT_DELAY   5             // 默认步进延迟(ms)，已优化为快速启动

/* 电机状态 */
typedef enum {
    MOTOR_IDLE = 0,
    MOTOR_RUNNING,
    MOTOR_COMPLETED,
    MOTOR_ERROR
} Motor_StateTypeDef;

/* 驱动模式 */
typedef enum {
    DRIVE_MODE_8STEP,  // 8步（半步，精度高）
    DRIVE_MODE_4STEP   // 4步（全步，力矩大，默认）
} Motor_DriveModeTypeDef;

/* 函数声明 */

void Motor_Init(void);
void Motor_Rotate_Steps(int32_t steps, uint16_t delay_ms);
void Motor_Rotate_Angle(float angle, uint16_t delay_ms);
void Motor_Stop(void);
Motor_StateTypeDef Motor_GetState(void);
void Motor_Test_28BYJ48(void);
void Motor_Quick_Drive_Test(void);
static void Motor_Set_Drive_Mode(Motor_DriveModeTypeDef mode);
void Motor_Light_Control(int32_t steps); // 新增：光照联动窗帘函数
uint8_t Curtain_Get_Open_Percent(void);  // 新增：获取窗帘打开百分比
#include "motor_freertos.h"  // 确保包含电机头文件

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_FREERTOS_H */