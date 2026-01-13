#include "sht20.h"


int fputc(int ch,FILE* stream)
{
	HAL_UART_Transmit(&huart1,(uint8_t*)&ch,1,5);
	return ch;
}



/*
 * 用于获取SHT20空气温湿度数字量的函数
 * 参数：温度数字量寄存器地址/湿度数字量寄存器地址
 * 返回值：获取的空气温度/湿度数字量的值
*/
uint16_t GET_Sht20_Hum_Tem(uint8_t reg_address)
{
	uint16_t value = 0;
	
	// 定义一个数组用于存储从机发送过来的数据
	// buf[0]存储接收到的高8位数据
	// buf[1]存储接收到的低8位数据
	uint8_t buf[2] = {0x00, 0x00};
	
	// 需要按照主机从从读取2个字节的协议格式编写代码
	HAL_I2C_Master_Transmit(&hi2c1, SHT20_ADDR_WRITE, &reg_address, 1, 100);
	
	HAL_Delay(90);

	HAL_I2C_Master_Receive(&hi2c1, SHT20_ADDR_READ, buf, sizeof(buf), 100);
	
	
	// 将低8位和高8位数据拼接
	value = ((buf[0] << 8) | buf[1]);

	return value;
}

/*
 * 将空气温湿度数字量转换为模拟量，并串口打印输出
 * 参数：温度的数字量、湿度的数字量
 * 返回值：无
*/
void TEM_HUM_Digital_To_Analog(uint16_t tem_digital, uint16_t hum_digital)
{
	// 定义两个变量用于存储温湿度模拟量
	float tem_analog = 0, hum_analog = 0;
	
	// 通过模数转换公式得到模拟量
	tem_analog = (float)tem_digital * 175.72 / 65536 - 46.85;
	hum_analog = (float)hum_digital * 125 / 65536 - 6;
	
	printf("TEM=%.2f, HUM=%.2f\n", tem_analog, hum_analog);
	HAL_Delay(1000);
}


void SHT20_SoftReset(void)
{
    uint8_t cmd = 0xFE;  // 软复位命令
    
    HAL_I2C_Master_Transmit(&hi2c1, SHT20_ADDR << 1, &cmd, 1, 100);
    HAL_Delay(20);  // 复位后需要15ms初始化时间
}

