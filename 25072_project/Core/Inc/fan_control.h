/* fan_control.h */
#ifndef __FAN_CONTROL_H
#define __FAN_CONTROL_H

#include "main.h"
#include "tim.h"
#include "stdio.h"


// 外部声明的HAL句柄（CubeMX生成的）
extern TIM_HandleTypeDef htim3;  // 假设TIM3控制PC6

// 风扇控制函数
void Fan_Init(void);
void Fan_On(void);
void Fan_Off(void);
void Fan_Set_Speed(uint8_t speed);  // 0-100%
uint8_t Fan_Get_Speed(void);
void Fan_Toggle(void);

#endif