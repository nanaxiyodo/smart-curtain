/**
  ******************************************************************************
  * @file   bsp_ap3216c.h
  * @brief  光强度、接近、红外传感器AP3216C驱动头文件
  *          
  ******************************************************************************
  */
#ifndef __BSP_AP3216C_H__
#define __BSP_AP3216C_H__

#include "main.h"

// I2C地址定义                            从机地址
#define AP3216C_ADDR        0x1E
#define AP3216C_ADDR_READ   0x3D    // 读取地址
#define AP3216C_ADDR_WRITE  0x3C    // 写入地址

// 系统寄存器
#define AP3216C_SYS_CONFIGURATION_REG       0x00    // 系统配置寄存器
#define AP3216C_SYS_INT_STATUS_REG          0x01    // 中断状态寄存器
#define AP3216C_SYS_INT_CLEAR_MANNER_REG    0x02    // 中断清除方式寄存器

//                                                   三种数据存放位置

#define AP3216C_IR_DATA_L_REG               0x0A    // 红外数据低字节
#define AP3216C_IR_DATA_H_REG               0x0B    // 红外数据高字节

#define AP3216C_ALS_DATA_L_REG              0x0C    // 环境光数据低字节
#define AP3216C_ALS_DATA_H_REG              0x0D    // 环境光数据高字节

#define AP3216C_PS_DATA_L_REG               0x0E    // 接近传感数据低字节
#define AP3216C_PS_DATA_H_REG               0x0F    // 接近传感数据高字节

// 环境光传感器(ALS)寄存器
#define AP3216C_ALS_CONFIGURATION_REG       0x10    // ALS配置寄存器
#define AP3216C_ALS_CALIBRATION_REG         0x19    // ALS校准寄存器
#define AP3216C_ALS_THRESHOLD_LOW_L_REG     0x1A    // ALS低阈值低字节
#define AP3216C_ALS_THRESHOLD_LOW_H_REG     0x1B    // ALS低阈值高字节
#define AP3216C_ALS_THRESHOLD_HIGH_L_REG    0x1C    // ALS高阈值低字节
#define AP3216C_ALS_THRESHOLD_HIGH_H_REG    0x1D    // ALS高阈值高字节

// 接近传感器(PS)寄存器
#define AP3216C_PS_CONFIGURATION_REG       0x20    // PS配置寄存器
#define AP3216C_PS_LED_DRIVER_REG           0x21    // PS LED驱动寄存器
#define AP3216C_PS_INT_FORM_REG             0x22    // PS中断形式寄存器
#define AP3216C_PS_MEAN_TIME_REG           0x23    // PS平均时间寄存器
#define AP3216C_PS_LED_WAITING_TIME_REG     0x24    // PS LED等待时间寄存器
#define AP3216C_PS_CALIBRATION_L_REG        0x28    // PS校准低字节
#define AP3216C_PS_CALIBRATION_H_REG        0x29    // PS校准高字节
#define AP3216C_PS_THRESHOLD_LOW_L_REG      0x2A    // PS低阈值低字节
#define AP3216C_PS_THRESHOLD_LOW_H_REG      0x2B    // PS低阈值高字节
#define AP3216C_PS_THRESHOLD_HIGH_L_REG     0x2C    // PS高阈值低字节
#define AP3216C_PS_THRESHOLD_HIGH_H_REG     0x2D    // PS高阈值高字节

// 中断配置函数
void AP_INT_Config(void);

// 工作模式定义发送给0x00转换模式
enum ap3216c_mode_value {
    AP3216C_MODE_POWER_DOWN,        // 关机模式（默认）
    AP3216C_MODE_ALS,               // 仅环境光功能开启
    AP3216C_MODE_PS,                // 接近传感+红外功能开启
    AP3216C_MODE_ALS_AND_PS,        // 环境光和接近传感同时开启
    AP3216C_MODE_SW_RESET,          // 软件复位
    AP3216C_MODE_ALS_ONCE,         // 环境光单次测量
    AP3216C_MODE_PS_ONCE,           // 接近传感单次测量
    AP3216C_MODE_ALS_AND_PS_ONCE,   // 环境光和接近传感同时单次测量
};

// 中断清除方式
enum ap3216c_int_clear_manner {
    AP3216C_INT_CLEAR_MANNER_BY_READING,    // 通过读取数据寄存器自动清除中断（默认）
    AP3216C_ALS_CLEAR_MANNER_BY_SOFTWARE,   // 通过软件写入1到地址0x01的每位来清除
};

// 环境光测量范围设置
enum als_range {
    AP3216C_ALS_RANGE_20661,    // 分辨率 = 0.35 勒克斯/计数（默认）
    AP3216C_ALS_RANGE_5162,     // 分辨率 = 0.0788 勒克斯/计数
    AP3216C_ALS_RANGE_1291,     // 分辨率 = 0.0197 勒克斯/计数
    AP3216C_ALS_RANGE_323,      // 分辨率 = 0.0049 勒克斯/计数
};
typedef enum als_range als_range_t;

// 接近传感器增益设置
enum ps_gain {
    AP3216C_PS_GAIN1,    // 检测距离 ×1
    AP3216C_PS_GAIN2,    // 检测距离 ×2（默认）
    AP3216C_PS_GAIN4,    // 检测距离 ×4
    AP3216C_PS_GAIN8,    // 检测距离 ×8
};
typedef enum ps_gain ps_gain_t;

// 配置命令参数
enum ap3216c_cmd {
    AP3216C_SYSTEM_MODE,            // 系统配置（默认：000）
    AP3216C_INT_PARAM,             // 中断清除方式（默认：0）
    AP3216C_ALS_RANGE,             // 环境光动态范围（默认：00）
    AP3216C_ALS_PERSIST,           // 环境光持久性（默认：0000）
    AP3216C_ALS_CALIBRATION,       // 环境光窗口损耗校准（默认：0x40）
    AP3216C_ALS_LOW_THRESHOLD_L,   // 环境光低阈值低字节（默认：0x00）
    AP3216C_ALS_LOW_THRESHOLD_H,   // 环境光低阈值高字节（默认：0x00）
    AP3216C_ALS_HIGH_THRESHOLD_L,  // 环境光高阈值低字节（默认：0xFF）
    AP3216C_ALS_HIGH_THRESHOLD_H,  // 环境光高阈值高字节（默认：0xFF）
	
	
    AP3216C_PS_INTEGRATED_TIME,    // 接近传感积分时间选择（默认：0000）
    AP3216C_PS_GAIN,               // 接近传感增益（默认：01）
    AP3216C_PS_PERSIST,            // 中断滤波器（默认：01）
    AP3216C_PS_LED_CONTROL,        // LED脉冲控制（默认：01）
    AP3216C_PS_LED_DRIVER_RATIO,   // LED驱动比率（默认：11）
    AP3216C_PS_INT_MODE,           // 接近传感中断模式（默认：0x01）
    AP3216C_PS_MEAN_TIME,          // 接近传感平均时间（默认：0x00）
    AP3216C_PS_WAITING_TIME,       // 接近传感LED等待时间（默认：0x00）
    AP3216C_PS_CALIBRATION_L,      // 接近传感校准低字节（默认：0x00）
    AP3216C_PS_CALIBRATION_H,      // 接近传感校准高字节（默认：0x00）
    AP3216C_PS_LOW_THRESHOLD_L,    // 接近传感低阈值低字节（默认：0x00）
    AP3216C_PS_LOW_THRESHOLD_H,    // 接近传感低阈值高字节（默认：0x00）
    AP3216C_PS_HIGH_THRESHOLD_L,   // 接近传感高阈值低字节（默认：0xFF）
    AP3216C_PS_HIGH_THRESHOLD_H,   // 接近传感高阈值高字节（默认：0xFF）
};
typedef enum ap3216c_cmd ap3216c_cmd_t;

// 中断阈值结构体
struct ap3216c_threshold {
    uint16_t min;           // 最小阈值（环境光：16位，接近传感：10位可用）
    uint16_t max;           // 最大阈值（环境光：16位，接近传感：10位可用）
    uint8_t noises_time;    // 中断触发的噪声滤波时间
};
typedef struct ap3216c_threshold ap3216c_threshold_t;

// 函数声明

/**
 * @brief 获取中断状态
 * @return 中断状态值
 */
uint8_t ap3216c_get_IntStatus(void);

/**
 * @brief 初始化AP3216C传感器设备驱动
 */
void ap3216c_init(void);

/**
 * @brief 从AP3216C传感器读取环境光数据
 * @return 环境光测量值转换为uint16_t数据
 */
uint16_t ap3216c_read_ambient_light(void);

/**
 * @brief 从AP3216C传感器读取接近数据
 * @return 接近测量值
 */
uint16_t ap3216c_read_ps_data(void);

/**
 * @brief 从AP3216C传感器读取红外数据
 * @return 红外测量值
 */
uint16_t ap3216c_read_ir_data(void);

/**
 * @brief 设置AP3216C传感器参数
 * @param cmd 参数命令
 * @param value 命令寄存器的设置值
 */
void ap3216c_set_param(ap3216c_cmd_t cmd, uint8_t value);

/**
 * @brief 获取AP3216C传感器参数
 * @param cmd 参数命令
 * @param value 存储获取的参数值的指针
 */
void ap3216c_get_param(ap3216c_cmd_t cmd, uint8_t *value);

// AP3216C数据结构体
typedef struct {
    uint16_t ALS;   // 环境光传感器值
    uint16_t PS;    // 接近传感器值
    uint16_t IR;    // 红外传感器值
} StruAP3216C_Val;

#endif /* __BSP_AP3216C_H__ */