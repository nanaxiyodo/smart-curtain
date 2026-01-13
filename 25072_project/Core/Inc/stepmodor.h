/**
 ****************************************************************************************************
 * @file        stepmotor.h
 * @author      送外卖的工程师
 * @version     V1.0
 * @date        2025-12-14
 * @brief       步进电机驱动代码
 ****************************************************************************************************
 * @attention
 *
 * 实验平台:STM32F103C8T6
 *     CSDN:送外卖的工程师
 * 技术指导VX:wmz14026
 * 淘宝店铺:小马科技
 * 闲鱼店铺:送外卖的工程师
 *
 * 修改说明
 * V1.0.0.251214
 * 第一次发布
 * 注：长期接各种项目设计，提供仿真、实物、原理图、PCB、代码工程、后期指导、操作视频、
   说明文档、各种报告、后期指导等。
 ****************************************************************************************************
 */
#ifndef __STEPMOTOR_H
#define	__STEPMOTOR_H
#include "delay.h"
#include "main.h"
 
 
// 步进电机 GPIO宏定义
 
#define MOTOR_GPIO_RCC_EN             __HAL_RCC_GPIOA_CLK_ENABLE();
#define MOTOR_A                       GPIO_PIN_1
#define MOTOR_B                       GPIO_PIN_2
#define MOTOR_C                       GPIO_PIN_3
#define MOTOR_D                       GPIO_PIN_4
#define MOTOR_PROT                    GPIOA
 
 
 
#define MOTOR_A_LOW	 		HAL_GPIO_WritePin(MOTOR_PROT,MOTOR_A,GPIO_PIN_RESET)
#define MOTOR_A_HIGH	 	HAL_GPIO_WritePin(MOTOR_PROT,MOTOR_A,GPIO_PIN_SET)
 
#define MOTOR_B_LOW	 	    HAL_GPIO_WritePin(MOTOR_PROT,MOTOR_B,GPIO_PIN_RESET)
#define MOTOR_B_HIGH 	    HAL_GPIO_WritePin(MOTOR_PROT,MOTOR_B,GPIO_PIN_SET)
 
#define MOTOR_C_LOW 	    HAL_GPIO_WritePin(MOTOR_PROT,MOTOR_C,GPIO_PIN_RESET)
#define MOTOR_C_HIGH 	    HAL_GPIO_WritePin(MOTOR_PROT,MOTOR_C,GPIO_PIN_SET)
 
#define MOTOR_D_LOW  	    HAL_GPIO_WritePin(MOTOR_PROT,MOTOR_D,GPIO_PIN_RESET)
#define MOTOR_D_HIGH 	    HAL_GPIO_WritePin(MOTOR_PROT,MOTOR_D,GPIO_PIN_SET)
 
 
 
void MOTOR_Init(void);
void MOTOR_Rhythm_4_1_4(uint8_t step,uint8_t dly);
void MOTOR_Direction(uint8_t dir,uint8_t num,uint8_t dly);
void MOTOR_Direction_Angle(uint8_t dir,uint8_t num,uint16_t angle,uint8_t dly);
void MOTOR_STOP(void);
#endif
 
 
 