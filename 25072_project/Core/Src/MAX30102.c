#include "MAX30201.h"

#include <string.h>

/* 全局变量 */
static I2C_HandleTypeDef *hi2c_max30102;

/* 私有函数声明 */
static uint8_t MAX30102_ReadRegister(uint8_t reg);
static void MAX30102_WriteRegister(uint8_t reg, uint8_t value);

/**
 * @brief 初始化MAX30102
 * @param hi2c: I2C句柄指针
 */
void MAX30102_Init(I2C_HandleTypeDef *hi2c)
{
    hi2c_max30102 = hi2c;
    
    // 等待传感器上电稳定
    HAL_Delay(100);
    
    // 检查器件ID
    uint8_t part_id = MAX30102_ReadReg(REG_PART_ID);
    uint8_t rev_id = MAX30102_ReadReg(REG_REV_ID);
    
    // 验证器件ID（MAX30102应为0x15）
    if(part_id != 0x15) {
        // 器件ID错误，处理错误
        while(1);
    }
    
    // 复位传感器
    MAX30102_Reset();//把芯片恢复到出厂设置
    
    // 配置传感器
    MAX30102_Setup();//配置芯片的工作参数
}

/**
 * @brief 读取寄存器
 * @param reg: 寄存器地址
 * @return 寄存器值
 */
uint8_t MAX30102_ReadReg(uint8_t reg)
{
    return MAX30102_ReadRegister(reg);
}

/**
 * @brief 写入寄存器
 * @param reg: 寄存器地址
 * @param value: 要写入的值
 */
void MAX30102_WriteReg(uint8_t reg, uint8_t value)
{
    MAX30102_WriteRegister(reg, value);
}

/**
 * @brief 复位MAX30102
 */
void MAX30102_Reset(void)
{
    // 设置复位位（自动清除）
    MAX30102_WriteRegister(REG_MODE_CONFIG, 0x40);
    
    // 等待复位完成
    HAL_Delay(10);
}

/**
 * @brief 基础配置（血氧模式）
 */
void MAX30102_Setup(void)
{
    // 1. 清空中断状态
    MAX30102_ReadRegister(REG_INTR_STATUS_1);
    MAX30102_ReadRegister(REG_INTR_STATUS_2);
    
    // 2. 配置FIFO
    // 样本平均：4个样本平均（010）
    // FIFO满后回滚：启用（1）
    // FIFO几乎满阈值：17个样本（0xF）
    MAX30102_WriteRegister(REG_FIFO_CONFIG, 0x4F);
    
    // 3. 配置模式：关断模式（先关闭）
    MAX30102_WriteRegister(REG_MODE_CONFIG, MODE_SPO2);
    
    // 4. 配置SpO2参数
    // ADC范围：2048nA（00）
    // 采样率：100Hz（001）
    // LED脉冲宽度：411μs（11）- 18位分辨率
    uint8_t spo2_config = (ADC_RANGE_2048 << 5) | (SAMPLING_RATE_100 << 2) | PULSE_WIDTH_411;
    MAX30102_WriteRegister(REG_SPO2_CONFIG, spo2_config);
    
    // 5. 设置LED电流
    // 红色LED：7.6mA
    // 红外LED：7.6mA
    MAX30102_WriteRegister(REG_LED1_PA, LED_CURRENT_7_6MA);
    MAX30102_WriteRegister(REG_LED2_PA, LED_CURRENT_7_6MA);
    
    // 6. 配置多LED模式（血氧模式使用默认：红+红外交替）
    MAX30102_WriteRegister(REG_MULTI_LED_CTRL1, 0x21); // SLOT1=红色, SLOT2=红外
    MAX30102_WriteRegister(REG_MULTI_LED_CTRL2, 0x00); // SLOT3和SLOT4禁用
    
    // 7. 启用中断（根据需要）
    // 启用FIFO几乎满中断和新数据就绪中断
    MAX30102_WriteRegister(REG_INTR_ENABLE_1, 0xC0); // A_FULL_EN + PPG_RDY_EN
    
    // 8. 启用接近检测（可选）
    // MAX30102_WriteRegister(REG_INTR_ENABLE_1, 0xD0); // 启用接近检测中断
    
    // 9. 设置接近阈值（可选）
    // MAX30102_WriteRegister(REG_PROX_INT_THRESH, 0x20);
}

/**
 * @brief 读取FIFO中的一个样本
 * @param sample: 存储样本的结构体指针
 * @return 0:成功 1:失败
 */
uint8_t MAX30102_ReadFIFO(MAX30102_Sample *sample)
{
    uint8_t buffer[6];
    
    // 读取6个字节（红色3字节 + 红外3字节）
    if(HAL_I2C_Mem_Read(hi2c_max30102, MAX30102_I2C_ADDR_READ, 
                       REG_FIFO_DATA, I2C_MEMADD_SIZE_8BIT,
                       buffer, 6, 100) != HAL_OK) {
        return 1; // 读取失败
    }
    
    // 解析数据（左对齐的18位数据）
    sample->red = (buffer[0] << 16) | (buffer[1] << 8) | buffer[2];
    sample->ir = (buffer[3] << 16) | (buffer[4] << 8) | buffer[5];
    
    // 右移使数据对齐（去掉低6位未使用的位）
    sample->red >>= 6;
    sample->ir >>= 6;
    
    return 0; // 成功
}

/**
 * @brief 获取FIFO中可用的样本数
 * @return 可用样本数
 */
uint8_t MAX30102_AvailableSamples(void)
{
    uint8_t write_ptr = MAX30102_ReadRegister(REG_FIFO_WR_PTR);
    uint8_t read_ptr = MAX30102_ReadRegister(REG_FIFO_RD_PTR);
    
    if(write_ptr >= read_ptr) {
        return write_ptr - read_ptr;
    } else {
        return 32 - read_ptr + write_ptr; // 处理回滚
    }
}

/**
 * @brief 读取芯片温度
 * @return 温度值（摄氏度）
 */
float MAX30102_ReadTemperature(void)
{
    // 启动温度转换
    MAX30102_WriteRegister(REG_TEMP_CONFIG, 0x01);
    
    // 等待转换完成
    HAL_Delay(50);
    
    // 读取温度整数部分
    uint8_t temp_int = MAX30102_ReadRegister(REG_TEMP_INTEGER);
    uint8_t temp_frac = MAX30102_ReadRegister(REG_TEMP_FRACTION);
    
    // 计算温度（2的补码）
    int8_t temp_int_signed = (int8_t)temp_int;
    float temperature = (float)temp_int_signed + ((float)temp_frac * 0.0625f);
    
    return temperature;
}

/**
 * @brief 私有：读取单个寄存器
 */
static uint8_t MAX30102_ReadRegister(uint8_t reg)
{
    uint8_t data = 0;
    HAL_I2C_Mem_Read(hi2c_max30102, MAX30102_I2C_ADDR_READ, 
                     reg, I2C_MEMADD_SIZE_8BIT,
                     &data, 1, 100);
    return data;
}

/**
 * @brief 私有：写入单个寄存器
 */
static void MAX30102_WriteRegister(uint8_t reg, uint8_t value)
{
    HAL_I2C_Mem_Write(hi2c_max30102, MAX30102_I2C_ADDR_WRITE, 
                      reg, I2C_MEMADD_SIZE_8BIT,
                      &value, 1, 100);
}