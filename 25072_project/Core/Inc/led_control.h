/* led_control.h */
#ifndef __LED_CONTROL_H
#define __LED_CONTROL_H

#include "main.h"
#include "gpio.h"
#include "stdio.h"
// 定义PC13引脚
#define LED_PIN GPIO_PIN_13
#define LED_PORT GPIOC

// LED控制函数
void LED_Init(void);
void LED_On(void);
void LED_Off(void);
void LED_Toggle(void);
uint8_t LED_Get_State(void);

#endif