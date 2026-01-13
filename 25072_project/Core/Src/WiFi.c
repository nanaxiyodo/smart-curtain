#include "WiFi.h"

// 发送AT指令并等待"OK"响应
uint32_t wifi_config(char *cmd,uint16_t time)
{
    // 串口5发送AT指令（自动加\r\n换行）
    u5_printf("%s\r\n",cmd);

    // 超时等待"OK"响应
    while(time--)
    {
        if(strstr((char *)RecvBuf,"OK")!= NULL) // 检测接收缓冲区中的"OK"
        {
            break;
        }
        u1_printf("time:%d\n", time); // 串口1打印超时倒计时（调试）
        HAL_Delay(50);
    }
    memset(RecvBuf,0,sizeof(RecvBuf)); // 清空接收缓冲区，避免残留

    return time > 0 ? 0 : -1; // 有剩余时间=成功，否则失败
}

// 连接指定WiFi热点
uint32_t wifi_connect(char * ssid,char * password)
{
    // 发送WiFi连接AT指令
    u5_printf("AT+CWJAP=\"%s\",\"%s\"\r\n",ssid,password);
    uint16_t time = 300; // 超时30秒（300*100ms）
    uint16_t i = 0;

    while(time--)
    {
        if(strstr((char *)RecvBuf,"OK") != NULL) // 检测连接成功响应
        {
            break;
        }
        u1_printf("wifi connect.......%d\n",i++); // 打印连接进度（调试）
        HAL_Delay(1000);
    }
    memset(RecvBuf,0,sizeof(RecvBuf)); // 清空缓冲区

    return time > 0 ? 0 : -1;
}

// 连接TCP服务器
uint32_t wifi_connecTCP(char *IP,int Port)
{
    // 发送TCP连接AT指令
    u5_printf("AT+CIPSTART=\"TCP\",\"%s\",%d\r\n",IP,Port);
    uint16_t time = 70; // 超时7秒（70*100ms）
    uint16_t i = 0;

    while(time--)
    {
        if(strstr((char *)RecvBuf,"OK") != NULL) // 检测TCP连接成功
        {
            break;
        }
        u1_printf("TCP connect.......%d\n",i++); // 打印连接进度（调试）
        HAL_Delay(100);
    }

    return time > 0 ? 0 : -1;
}

// 向 PC 端发送 ACK 反馈（UART 发送，和接收波特率一致）
void UART_Send_ACK(const char *cmd) {
  char ack_buf[64];
  sprintf(ack_buf, "ACK:%s\r\n", cmd);  // 格式：ACK:命令内容
  HAL_UART_Transmit(&huart5, (uint8_t*)ack_buf, strlen(ack_buf), 100);  // 100ms 超时
}

// TCP透传模式发送数据
uint32_t TCP_send(char *data)
{
    u5_printf("%s",data); // 数据直接通过串口5发送（透传模式自动转发）
    return 0;
}

