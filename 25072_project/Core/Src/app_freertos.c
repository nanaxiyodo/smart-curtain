/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : app_freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os2.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdint.h"
#include "main.h"
#include "gpio.h"
#include "i2c.h"
#include "usart.h"
#include "stdio.h"
#include <stdlib.h> 


#include "sht20.h"
#include "AP3216C.h"
#include "MAX30201.h"
#include "WiFi.h"
#include "motor_freertos.h"
#include "led_control.h"
#include "fan_control.h"



#include "up.h"
#include "stm32u5xx.h"                  // Device header

#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
extern uint8_t RecvBuf[2048];
volatile extern uint8_t flag;
extern uint8_t value;
extern uint16_t RecvLen;  // 新增：记录当前收到了多少字节（关键）


// 定义传感器数据结构体
typedef struct {
    float temp;      // 温度
    float hum;       // 湿度  
    float light;     // 光照
    uint16_t proximity; // 接近距离（新增）
    uint16_t ir;       // 红外值（新增）
} SensorData;

typedef enum {
    NETWORK_DISCONNECTED = 0,    // 未连接
    NETWORK_WIFI_CONNECTED,     // WiFi已连接
    NETWORK_TCP_CONNECTED        // TCP已连接
} NetworkStatus_t;

typedef enum {
    MODE_AUTO = 0,    // 自动模式
    MODE_MANUAL       // 手动模式
} ControlMode_t;

volatile ControlMode_t gControlMode = MODE_AUTO;  // 默认自动模式
volatile uint8_t gManualOverride = 0;           // 手动覆盖标志

volatile NetworkStatus_t gNetworkStatus = NETWORK_DISCONNECTED;


#define LIGHT_HIGH_THRESHOLD 1000.0f  // 光照过高阈值 (lux)
 #define LIGHT_LOW_THRESHOLD 50.0f     // 光照过低阈值 (lux)
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
// 在app_freertos.c顶部添加
osMutexId_t i2cMutexHandle;



/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for UARTTask */
osThreadId_t UARTTaskHandle;
const osThreadAttr_t UARTTask_attributes = {
  .name = "UARTTask",
  .priority = (osPriority_t) osPriorityAboveNormal4,
  .stack_size = 256 * 4
};
/* Definitions for SensorTask */
osThreadId_t SensorTaskHandle;
const osThreadAttr_t SensorTask_attributes = {
  .name = " SensorTask",
  .priority = (osPriority_t) osPriorityNormal3,
  .stack_size = 256 * 4
};
/* Definitions for NetworkTask */
osThreadId_t NetworkTaskHandle;
const osThreadAttr_t NetworkTask_attributes = {
  .name = "NetworkTask",
  .priority = (osPriority_t) osPriorityLow1,
  .stack_size = 512 * 4
};
/* Definitions for SendTask */
osThreadId_t SendTaskHandle;
const osThreadAttr_t SendTask_attributes = {
  .name = "SendTask",
  .priority = (osPriority_t) osPriorityBelowNormal2,
  .stack_size = 512 * 4
};
/* Definitions for sensorDataQueue */
osMessageQueueId_t sensorDataQueueHandle;
const osMessageQueueAttr_t sensorDataQueue_attributes = {
  .name = "sensorDataQueue"
};
/* Definitions for netStatusQueue */
osMessageQueueId_t netStatusQueueHandle;
const osMessageQueueAttr_t netStatusQueue_attributes = {
  .name = "netStatusQueue"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void UARTTask(void *argument);
void SensorTask(void *argument);
void NetworkTask(void *argument);
void SendTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */
		Motor_Init();
    
    // 3. 先运行单步测试（验证接线和序列是否正常）
    //Motor_Test_28BYJ48();
    //HAL_Delay(2000);
    
    // 4. 快速驱动测试（电机转动明显）
    //Motor_Quick_Drive_Test();
	
	  Fan_Init();  // 风扇PWM初始化
    LED_Init();  // LED初始化
    
  //  printf("设备初始化完成:\n");
  //  printf("  - 步进电机: PA4-PA7\n");
   // printf("  - 风扇: PC6 (TIM3_PWM)\n");
    //printf("  - LED: PC13\n");
  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */
  /* creation of sensorDataQueue */
  sensorDataQueueHandle = osMessageQueueNew (10, sizeof(SensorData), &sensorDataQueue_attributes);
  /* creation of netStatusQueue */
  netStatusQueueHandle = osMessageQueueNew (5, sizeof(int), &netStatusQueue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */
  /* creation of UARTTask */
  UARTTaskHandle = osThreadNew(UARTTask, NULL, &UARTTask_attributes);

  /* creation of SensorTask */
   SensorTaskHandle = osThreadNew(SensorTask, NULL, & SensorTask_attributes);

  /* creation of NetworkTask */
  NetworkTaskHandle = osThreadNew(NetworkTask, NULL, &NetworkTask_attributes);

  /* creation of SendTask */
  SendTaskHandle = osThreadNew(SendTask, NULL, &SendTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}
/* USER CODE BEGIN Header_UARTTask */
/**
* @brief Function implementing the UARTTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_UARTTask */
void UARTTask(void *argument)
{
  /* USER CODE BEGIN UARTTask */
    uint8_t rx_buf[256];
    uint8_t rx_index = 0;
    
    for(;;)
    {
        if(flag == 1)
        {
            flag = 0;
            
            for(int i = 0; i < value; i++) {
                if(RecvBuf[i] == '\n' || RecvBuf[i] == '\r') {
                    rx_buf[rx_index] = '\0';
                    
                    // 1. 先判断是否是模式切换命令
                    if(strstr((char*)rx_buf, "MODE:")) {
                        printf("收到模式命令: %s\n", rx_buf);
                        
                        if(strstr((char*)rx_buf, "MODE:AUTO")) {
                            gControlMode = MODE_AUTO;
                            gManualOverride = 0;
                            printf("切换到自动模式\n");
                            UART_Send_ACK("MODE:AUTO");
                        }
                        else if(strstr((char*)rx_buf, "MODE:MANUAL")) {
                            gControlMode = MODE_MANUAL;
                            printf("切换到手动模式\n");
                            UART_Send_ACK("MODE:MANUAL");
                        }
                    }
                    // 2. 手动模式下的电机控制
                    else if(gControlMode == MODE_MANUAL && strstr((char*)rx_buf, "MOTOR:")) {
                        printf("手动模式-收到电机命令: %s\n", rx_buf);
                        
                        if(strstr((char*)rx_buf, "MOTOR:FORWARD")) {
                            char *ptr = strstr((char*)rx_buf, "FORWARD:");
                            if(ptr) {
                                ptr += 8;
                                int32_t steps = atoi(ptr);
                                printf("手动控制-电机正转 %ld 步\n", steps);
                                Motor_Rotate_Steps(steps, 5);
                                gManualOverride = 1;  // 设置手动覆盖标志
                            }
                        }
                        else if(strstr((char*)rx_buf, "MOTOR:REVERSE")) {
                            char *ptr = strstr((char*)rx_buf, "REVERSE:");
                            if(ptr) {
                                ptr += 8;
                                int32_t steps = atoi(ptr);
                                steps = -steps;
                                printf("手动控制-电机反转 %ld 步\n", -steps);
                                Motor_Rotate_Steps(steps, 5);
                                gManualOverride = 1;  // 设置手动覆盖标志
                            }
                        }
                        else if(strstr((char*)rx_buf, "MOTOR:STOP")) {
                            printf("手动控制-电机停止\n");
                            Motor_Stop();
                            gManualOverride = 0;  // 清除手动覆盖标志
                        }
                    }
                    // 3. 设备控制命令（原有代码，两种模式都有效）
                    else if(strstr((char*)rx_buf, "DEVICE:")) {
                        // 原有的风扇、LED控制逻辑保持不变
                        if(strstr((char*)rx_buf, "DEVICE:FAN:ON")) {
                            printf("收到风扇开启命令\n");
                            Fan_On();
                        }
                        else if(strstr((char*)rx_buf, "DEVICE:FAN:OFF")) {
                            printf("收到风扇关闭命令\n");
                            Fan_Off();
                        }
                        else if(strstr((char*)rx_buf, "DEVICE:FAN:SPEED:")) {
                            char *ptr = strstr((char*)rx_buf, "SPEED:");
                            if(ptr) {
                                ptr += 6;
                                uint8_t speed = atoi(ptr);
                                Fan_Set_Speed(speed);
                                printf("设置风扇速度: %d%%\n", speed);
                            }
                        }
                        else if(strstr((char*)rx_buf, "DEVICE:FAN:TOGGLE")) {
                            printf("收到风扇切换命令\n");
                            if(Fan_Get_Speed() > 0) {
                                Fan_Off();
                            } else {
                                Fan_On();
                            }
                        }
                        else if(strstr((char*)rx_buf, "DEVICE:LED:ON")) {
                            printf("收到LED开启命令\n");
                            LED_On();
                        }
                        else if(strstr((char*)rx_buf, "DEVICE:LED:OFF")) {
                            printf("收到LED关闭命令\n");
                            LED_Off();
                        }
                        else if(strstr((char*)rx_buf, "DEVICE:LED:TOGGLE")) {
                            printf("收到LED翻转命令\n");
                            LED_Toggle();
                        }
                    }
                    // 4. 自动模式下的电机命令（拒绝执行）
                    else if(gControlMode == MODE_AUTO && strstr((char*)rx_buf, "MOTOR:")) {
                        printf("自动模式下拒绝手动电机控制，请先切换到手动模式\n");
                        UART_Send_ACK("ERROR:AUTO_MODE_ACTIVE");
                    }
                    
                    rx_index = 0;
                } else {
                    if(rx_index < sizeof(rx_buf)-1) {
                        rx_buf[rx_index++] = RecvBuf[i];
                    }
                }
            }
            
            memset(RecvBuf, 0, sizeof(RecvBuf));
            HAL_UART_Receive_IT(&huart5, (uint8_t*)RecvBuf, sizeof(RecvBuf));
        }
        osDelay(10);
    }
  /* USER CODE END UARTTask */
}

/* USER CODE BEGIN Header_SensorTask */
/**
* @brief Function implementing the SensorTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_SensorTask */
void SensorTask(void *argument)
{
  /* USER CODE BEGIN SensorTask */
	
	
	SensorData sensorData;
	sensorData.hum=0;
	//suspendKnown();//挂起
	int hum_flag=0;
 uint8_t lastLightStatus = 0;
  uint8_t currentLightStatus = 0;
	uint16_t tem = 0;
	float temp=0;
	uint16_t hum = 0;
	uint16_t light = 0;
	uint16_t proximity = 0;
	uint16_t ir = 0;
  /* Infinite loop */
  for(;;)
  {
		
		
		//Test_ULN2003();
    // 1. 获取SHT20温湿度传感器数据
    // 1. 读取温度（等待测量完成）
    //printf("1. Starting temperature measurement...\n");
    tem = GET_Sht20_Hum_Tem(SHT20_TEM_CMD);  // 发送温度测量命令
  //  printf("Temperature command sent, waiting 100ms for measurement... %d\n", tem);//这里的tem值是对的
    sensorData.temp =((float)tem * 175.72) / 65536 - 46.85;
	//	printf("temp:%f\n\n",sensorData.temp);
		// SHT20_SoftReset();
    // 2. 读取湿度（等待测量完成）
		hum = GET_Sht20_Hum_Tem(SHT20_HUM_CMD);  // 发送湿度测量命令
	//	printf("hum:%d\n",hum);
    sensorData.hum =hum * 125/65536 - 6;
	//	printf("humd:%f\n\n",sensorData.hum);
	//	printf("tem:%f\n",sensorData.temp );
 //   printf("hum:%f\n",sensorData.hum);
		osDelay(100);

    // 3. 读取AP3216C数据
    light = ap3216c_read_ambient_light();
    osDelay(10);
    proximity = ap3216c_read_ps_data();
    osDelay(10);
    ir = ap3216c_read_ir_data();
    osDelay(10);

    // 4. 直接使用AP3216C的光照值（已经是lux单位，不需要转换）
		sensorData.light = light;  // 单位：勒克斯(lux)
    sensorData.proximity = proximity;  // 接近距离值
    sensorData.ir = ir;                // 红外值
    printf("Temp:%.2fC, Hum:%.2f%%, Light:%.2flux, Proximity:%d, IR:%d\n", 
                sensorData.temp, sensorData.hum, sensorData.light, 
                sensorData.proximity, sensorData.ir);
    // 5. 光照阈值检测和状态判断
		if(gControlMode == MODE_AUTO && !gManualOverride) {
			if(sensorData.light > LIGHT_HIGH_THRESHOLD) {
				currentLightStatus = 1; // 光照过高
		} else if(sensorData.light < LIGHT_LOW_THRESHOLD) {
				currentLightStatus = 2; // 光照过低
		} else {
				currentLightStatus = 0; // 光照正常
		}
    
    // 6. 检测状态变化（只在状态改变时执行动作）
		if(currentLightStatus != lastLightStatus) {
			switch(currentLightStatus) {
				case 0: // 恢复正常：停止电机
					printf("自动模式-光照正常，停止窗帘\n");
					Motor_Stop(); 
					UART_Send_ACK("AUTO:LIGHT:NORMAL,CURTAIN:STOP"); 
					break;
                        
				case 1: // 光照过高：关闭窗帘
					printf("自动模式-光照过高，关闭窗帘\n");
					if(Motor_GetState() != MOTOR_RUNNING) {
          Motor_Rotate_Steps(-128, 5);
						UART_Send_ACK("AUTO:LIGHT:HIGH,CURTAIN:CLOSE"); 
					}
					break;
                        
				case 2: // 光照过低：打开窗帘
					printf("自动模式-光照过低，打开窗帘\n");
					if(Motor_GetState() != MOTOR_RUNNING) {
          Motor_Rotate_Steps(128, 5);
						UART_Send_ACK("AUTO:LIGHT:LOW,CURTAIN:OPEN"); 
					}
					break;
                        
				default:
					printf("自动模式-光照异常，停止窗帘\n");
					Motor_Stop();
					UART_Send_ACK("AUTO:LIGHT:ERROR,CURTAIN:STOP");
					break;
			}
        lastLightStatus = currentLightStatus;
		}
		//上面自动控制
		
		} else {
            // 手动模式下，只监测但不控制
				if(sensorData.light > LIGHT_HIGH_THRESHOLD) {
					currentLightStatus = 1;
				} else if(sensorData.light < LIGHT_LOW_THRESHOLD) {
					currentLightStatus = 2;
				} else {
					currentLightStatus = 0;
				}
            
            // 更新状态但不执行控制
				if(currentLightStatus != lastLightStatus) {
					printf("手动模式-光照状态变化: %d (自动控制已禁用)\n", currentLightStatus);
					lastLightStatus = currentLightStatus;
				}
		}

    
    // 7. 打印所有传感器数据
   // printf("tem: %.2fC, hum: %.2f%%, light: %.2flux, jiejin: %d, red: %d\n\n",
          // sensorData.temp, sensorData.hum, sensorData.light, 
        //   sensorData.proximity, sensorData.ir);
   // HAL_Delay(1000);
    // 8. 发送到队列
		//if()//所有数据都正常，不是错误的数据
	//		{
			
			if(osMessageQueuePut(sensorDataQueueHandle, &sensorData, 0, 0) == osOK) {
				printf("get data over\n");
	//		}
		}
   //resumeKnown();//恢复

    osDelay(3000); // 3秒间隔
  }
  /* USER CODE END SensorTask */
}

/* USER CODE BEGIN Header_NetworkTask */
/**
* @brief Function implementing the NetworkTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_NetworkTask */
void NetworkTask(void *argument)
{
  /* USER CODE BEGIN NetworkTask */
  /* Infinite loop */
  char *ssid = "zxhzxh";
  char *password = "88888887"; 
  char *serverIP = "172.20.10.2";
  int serverPort = 12234;
  
  for(;;)
  { 
    if(gNetworkStatus == NETWORK_DISCONNECTED) {  // 未连接状态
      printf("Trying to connect WiFi...\n");
       suspendKnownTasks();  // 先注释掉，调试时不需要挂起其他任务
      
      // 配置WiFi
      wifi_config("AT+CWMODE=1", 100);      // STA模式
      osDelay(1000);  // 延时改为1000ms，100ms太短
      
      // 尝试连接WiFi
      if(wifi_connect(ssid, password) == 0) {
        printf("WiFi Connected\n");
        gNetworkStatus = NETWORK_WIFI_CONNECTED;  // 更新全局状态
      } else {
        printf("WiFi connection failed\n");
      }
    } 
    else if(gNetworkStatus == NETWORK_WIFI_CONNECTED) {  // WiFi已连接状态
     
			printf("WiFi connected - maintaining\n");
			// WiFi已连接，尝试TCP
        printf("WiFi connected, trying TCP...\n");
        
        // 连接TCP服务器
        if(wifi_connecTCP(serverIP, serverPort) == 0) {
          printf("TCP Connected\n");
          gNetworkStatus = NETWORK_TCP_CONNECTED;  // 更新全局状态
								//开启透传模式
					if(wifi_config("AT+CIPMODE=1", 100) == 0)
						printf("CIPMODE SUCCEED....\n");
			
			//准备发送数据
					if(wifi_config("AT+CIPSEND", 100) == 0)
						printf("Ready to send data to TCP Server ....\n");
				
				resumeKnownTasks();

        } else {
          printf("TCP connection failed\n");
					resumeKnownTasks();
        }
        
      // 可以添加连接状态检查
      // if(check_wifi_connection() == 0) {
      //   printf("WiFi connection lost! Reconnecting...\n");
      //   gNetworkStatus = NETWORK_DISCONNECTED;
      // }
    }
		 else if(gNetworkStatus == NETWORK_TCP_CONNECTED){
								//TCP启用
		}
    // 发送网络状态到队列
    int statusForQueue = (int)gNetworkStatus;
    osMessageQueuePut(netStatusQueueHandle, &statusForQueue, 0, 0);
    osDelay(5000); // 5秒检查一次
  }
  /* USER CODE END NetworkTask */
}

/* USER CODE BEGIN Header_SendTask */
/**
* @brief Function implementing the SendTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_SendTask */
void SendTask(void *argument)
{
  /* USER CODE BEGIN SendTask */
	
	
  /* Infinite loop */
  int connectionStatus = 0;
	 SensorData receivedData;
	
	
  /* Infinite loop */
  for(;;)
  {
    // 检查网络状态
    if(osMessageQueueGet(netStatusQueueHandle, &connectionStatus, 0, 100) == osOK) {
      // 更新连接状态
    }
    
    // 从队列获取传感器数据
    if(osMessageQueueGet(sensorDataQueueHandle, &receivedData, 0, 1000) == osOK) {
      if(connectionStatus == 2) {//tcp_mode
        // 网络已连接，发送数据
        char data[100];
        sprintf(data, "Temp:%.2fC, Hum:%.2f%%, Light:%.2flux, Proximity:%d, IR:%d\n", 
                receivedData.temp, receivedData.hum, receivedData.light, 
                receivedData.proximity, receivedData.ir);
				u5_printf("%s",data); // 数据直接通过串口5发送（透传模式自动转发）
        printf("Data sent: %s", data);
				
      } else {
        printf("Network disconnected, data not sent\n");
      }
    }
    
    osDelay(1000); // 100ms检查一次
  }
  /* USER CODE END SendTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
// 如果知道所有任务名，直接挂起指定任务
void suspendKnownTasks(void)
{
    // 挂除当前任务外的所有已知任务
    osThreadSuspend(SensorTaskHandle);     // 挂起传感器任务
    osThreadSuspend(UARTTaskHandle);    // 挂起中断任务
    osThreadSuspend(SendTaskHandle);       // 挂起发送任务
    // 注意：不要挂起自己！
    
    printf("All other tasks suspended\n");
}

void resumeKnownTasks(void)
{
    osThreadResume(SensorTaskHandle);     // 恢复传感器任务
    osThreadResume(UARTTaskHandle);    // 恢复中断任务
    osThreadResume(SendTaskHandle);       // 恢复发送任务
    
    printf("All tasks resumed\n");
}


/* USER CODE END Application */

