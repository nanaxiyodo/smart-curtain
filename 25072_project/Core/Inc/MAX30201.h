#ifndef __MAX30201_H
#define __MAX30201_H

#include "stdint.h"
#include "main.h"
#include "gpio.h"
#include "i2c.h"
#include "usart.h"
#include "stdio.h"
#include "stm32u5xx_it.h"  // 根据你的芯片系列修改

/* MAX30102 地址定义 */
#define MAX30102_I2C_ADDR_WRITE  0xAE  // 写地址
#define MAX30102_I2C_ADDR_READ   0xAF  // 读地址

/* 寄存器地址 */
#define REG_INTR_STATUS_1     0x00
#define REG_INTR_STATUS_2     0x01
#define REG_INTR_ENABLE_1     0x02
#define REG_INTR_ENABLE_2     0x03
#define REG_FIFO_WR_PTR       0x04
#define REG_OVF_COUNTER       0x05
#define REG_FIFO_RD_PTR       0x06
#define REG_FIFO_DATA         0x07
#define REG_FIFO_CONFIG       0x08
#define REG_MODE_CONFIG       0x09
#define REG_SPO2_CONFIG       0x0A
#define REG_LED1_PA           0x0C
#define REG_LED2_PA           0x0D
#define REG_PILOT_PA          0x10
#define REG_MULTI_LED_CTRL1   0x11
#define REG_MULTI_LED_CTRL2   0x12
#define REG_TEMP_INTEGER      0x1F
#define REG_TEMP_FRACTION     0x20
#define REG_TEMP_CONFIG       0x21
#define REG_PROX_INT_THRESH   0x30
#define REG_REV_ID            0xFE
#define REG_PART_ID           0xFF

/* 模式定义 */
#define MODE_HR_ONLY          0x02  // 仅心率模式（红色LED）
#define MODE_SPO2             0x03  // 血氧模式（红色+红外）
#define MODE_MULTI_LED        0x07  // 多LED模式

/* LED电流设置（典型值） */
#define LED_CURRENT_0MA       0x00
#define LED_CURRENT_4_4MA     0x08
#define LED_CURRENT_7_6MA     0x0F
#define LED_CURRENT_11MA      0x17
#define LED_CURRENT_14_2MA    0x1F
#define LED_CURRENT_17_4MA    0x27
#define LED_CURRENT_20_8MA    0x2F
#define LED_CURRENT_24MA      0x37
#define LED_CURRENT_27_1MA    0x3F
#define LED_CURRENT_30_6MA    0x47
#define LED_CURRENT_33_8MA    0x4F
#define LED_CURRENT_37MA      0x57
#define LED_CURRENT_40_2MA    0x5F
#define LED_CURRENT_43_6MA    0x67
#define LED_CURRENT_46_8MA    0x6F
#define LED_CURRENT_50MA      0xFF

/* 采样率定义 */
#define SAMPLING_RATE_50      0x00
#define SAMPLING_RATE_100     0x01
#define SAMPLING_RATE_200     0x02
#define SAMPLING_RATE_400     0x03
#define SAMPLING_RATE_800     0x04
#define SAMPLING_RATE_1000    0x05
#define SAMPLING_RATE_1600    0x06
#define SAMPLING_RATE_3200    0x07

/* LED脉冲宽度（影响分辨率） */
#define PULSE_WIDTH_69        0x00  // 15位分辨率
#define PULSE_WIDTH_118       0x01  // 16位分辨率
#define PULSE_WIDTH_215       0x02  // 17位分辨率
#define PULSE_WIDTH_411       0x03  // 18位分辨率

/* ADC范围 */
#define ADC_RANGE_2048        0x00  // 2048nA, 7.81pA/bit
#define ADC_RANGE_4096        0x01  // 4096nA, 15.63pA/bit
#define ADC_RANGE_8192        0x02  // 8192nA, 31.25pA/bit
#define ADC_RANGE_16384       0x03  // 16384nA, 62.5pA/bit

/* 数据结构体 */
typedef struct {
    uint32_t red;
    uint32_t ir;
} MAX30102_Sample;

/* 函数声明 */
void MAX30102_Init(I2C_HandleTypeDef *hi2c);
uint8_t MAX30102_ReadReg(uint8_t reg);
void MAX30102_WriteReg(uint8_t reg, uint8_t value);
void MAX30102_Reset(void);
void MAX30102_Setup(void);
uint8_t MAX30102_ReadFIFO(MAX30102_Sample *sample);
uint8_t MAX30102_AvailableSamples(void);
float MAX30102_ReadTemperature(void);

#endif