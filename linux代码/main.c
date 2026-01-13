#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "mqtt.h"
#include "parse_config.h"
#include "cJSON.h"

#define CONTROL_TOPIC "smart_home/control"  // 微信小程序控制主题
#define TCP_PORT 12234  // STM32连接端口

extern char data[1024];
extern int flags;

// TCP服务器相关变量
static int tcp_server_fd = -1;
static int client_fd = -1;
static pthread_t tcp_tid;

void parse_stm32_data(const char* buffer) {
        printf("收到STM32数据: %s\n", buffer);
        if (strstr(buffer, "MODE:") != NULL || 
        strstr(buffer, "DEVICE:") != NULL || 
        strstr(buffer, "MOTOR:") != NULL) {
        printf("过滤设备状态响应: %s\n", buffer);
        return; // 直接返回，不转发到MQTT
    }
  
    
    // 检查是否是传感器数据（包含温度信息）
    if (strstr(buffer, "Temp:") != NULL && strstr(buffer, "Hum:") != NULL) {
        // 解析格式: "Temp:25.60C, Hum:45.20%, Light:320.50lux, Proximity:150, IR:89"
        float temperature, humidity, light;
        int proximity, ir;
        
        if (sscanf(buffer, "Temp:%fC, Hum:%f%%, Light:%flux, Proximity:%d, IR:%d", 
                   &temperature, &humidity, &light, &proximity, &ir) == 5) {
            
            // 创建JSON格式数据
            cJSON *root = cJSON_CreateObject();
            cJSON_AddNumberToObject(root, "temperature", temperature);
            cJSON_AddNumberToObject(root, "humidity", humidity);
            cJSON_AddNumberToObject(root, "light", light);
            cJSON_AddNumberToObject(root, "proximity", proximity);
            cJSON_AddNumberToObject(root, "ir", ir);
            
            char *json_str = cJSON_PrintUnformatted(root);
            printf("转发MQTT传感器数据: %s\n", json_str);
            
            // 通过MQTT转发到主题 stm32/sensor_data
            mqtt_publish("stm32/sensor_data", json_str);
            
            cJSON_Delete(root);
            free(json_str);
        } else {
            printf("传感器数据解析失败: %s\n", buffer);
        }
    } else {
        // 如果是控制命令响应或其他数据，不转发到MQTT
        printf("忽略非传感器数据: %s\n", buffer);
    }
}

// 处理微信小程序的控制命令
void handle_control_command(const char* message) {
    printf("收到微信小程序控制命令: %s\n", message);

    cJSON *root = cJSON_Parse(message);
    if (!root) {
        printf("控制命令JSON解析错误\n");
        return;
    }
    
    cJSON *device = cJSON_GetObjectItem(root, "device");
    cJSON *command = cJSON_GetObjectItem(root, "command");
    
    if (device && command) {
        const char *device_str = device->valuestring;
        const char *command_str = command->valuestring;
        
        printf("设备: %s, 命令: %s\n", device_str, command_str);
        
        // 构建STM32控制命令
        char stm32_command[128];
        
        if (strcmp(device_str, "light") == 0) {
            if (strcmp(command_str, "on") == 0) {
                strcpy(stm32_command, "DEVICE:LED:ON");
                printf("控制命令: 打开灯光\n");
            } else if (strcmp(command_str, "off") == 0) {
                strcpy(stm32_command, "DEVICE:LED:OFF");
                printf("控制命令: 关闭灯光\n");
            } else {
                printf("未知灯光命令: %s\n", command_str);
                cJSON_Delete(root);
                return;
            }
        } 
        else if (strcmp(device_str, "fan") == 0) {
            if (strcmp(command_str, "on") == 0) {
                strcpy(stm32_command, "DEVICE:FAN:ON");
                printf("控制命令: 打开风扇\n");
            } else if (strcmp(command_str, "off") == 0) {
                strcpy(stm32_command, "DEVICE:FAN:OFF");
                printf("控制命令: 关闭风扇\n");
            } else {
                printf("未知风扇命令: %s\n", command_str);
                cJSON_Delete(root);
                return;
            }
        }
        /*else if (strcmp(device_str, "watering") == 0) {
            if (strcmp(command_str, "start") == 0) {
                strcpy(stm32_command, "DEVICE:WATERING:START");
                printf("控制命令: 开始浇水\n");
            } else if (strcmp(command_str, "stop") == 0) {
                strcpy(stm32_command, "DEVICE:WATERING:STOP");
                printf("控制命令: 停止浇水\n");
            } else {
                printf("未知浇水命令: %s\n", command_str);
                cJSON_Delete(root);
                return;
            }
        }*/
        else if (strcmp(device_str, "motor") == 0) {
            if (strcmp(command_str, "left") == 0) {
                strcpy(stm32_command, "MOTOR:FORWARD:256");  // 去掉\n
                printf("控制命令: 电机左转\n");
            } else if (strcmp(command_str, "right") == 0) {
                strcpy(stm32_command, "MOTOR:REVERSE:256");  // 去掉\n
                printf("控制命令: 电机右转\n");
            } else {
                printf("未知电机命令: %s\n", command_str);
                cJSON_Delete(root);
                return;
            }
        }
        else if (strcmp(device_str, "mode") == 0) {
    		if (strcmp(command_str, "auto") == 0) {
    		    strcpy(stm32_command, "MODE:AUTO");
   		     printf("控制命令: 切换到自动模式\n");
  		  } else if (strcmp(command_str, "manual") == 0) {
 		       strcpy(stm32_command, "MODE:MANUAL");
 		       printf("控制命令: 切换到手动模式\n");
 		   } else {
		        printf("未知模式命令: %s\n", command_str);
		        cJSON_Delete(root);
        		return;
   		 }
		}
        else {
            printf("未知设备类型: %s\n", device_str);
            cJSON_Delete(root);
            return;
        }
        
        // 发送给STM32
        if (client_fd > 0) {
            // 在发送时添加换行符
            char send_buffer[256];
            sprintf(send_buffer, "%s\n", stm32_command);  // 这里添加\n
            
            int sent = send(client_fd, send_buffer, strlen(send_buffer), 0);
            if (sent > 0) {
                printf("成功发送给STM32: %s\n", send_buffer);
            } else {
                printf("发送给STM32失败\n");
            }
        } else {
            printf("STM32未连接，无法发送控制命令\n");
        }
    } else {
        printf("控制命令格式错误，缺少device或command字段\n");
    }
    
    cJSON_Delete(root);
}

// TCP服务器线程函数
void* tcp_server_thread(void* arg) {
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    char buffer[1024];
    int bytes_read;
    
    // 创建TCP socket
    if ((tcp_server_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket创建失败");
        return NULL;
    }
    
    // 设置socket选项
    int opt = 1;
    if (setsockopt(tcp_server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt失败");
        close(tcp_server_fd);
        return NULL;
    }
    
    // 绑定地址
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(TCP_PORT);
    
    if (bind(tcp_server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind失败");
        close(tcp_server_fd);
        return NULL;
    }
    
    // 开始监听
    if (listen(tcp_server_fd, 5) < 0) {
        perror("listen失败");
        close(tcp_server_fd);
        return NULL;
    }
    
    printf("TCP服务器启动，监听端口 %d，等待STM32连接...\n", TCP_PORT);
    
    while (1) {
        // 接受客户端连接
        client_fd = accept(tcp_server_fd, (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) {
            perror("accept失败");
            continue;
        }
        
        printf("STM32已连接: %s:%d\n", 
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
        
        // 接收数据循环
        while ((bytes_read = recv(client_fd, buffer, sizeof(buffer)-1, 0)) > 0) {
            buffer[bytes_read] = '\0';
            parse_stm32_data(buffer);
        }
        
        if (bytes_read == 0) {
            printf("STM32正常断开连接\n");
        } else {
            perror("recv错误");
        }
        
        close(client_fd);
        client_fd = -1;
    }
    
    return NULL;
}

int main(int argc, char *argv[]) {
    // MQTT初始化
    if (0 != mqtt_init()) {
        puts("MQTT初始化失败");
        return -1;
    }
    
    // 订阅微信小程序控制主题
    if (mqtt_subscribe(CONTROL_TOPIC) < 0) {
        printf("订阅控制主题失败\n");
        return -1;
    } else {
        printf("已订阅控制主题: %s\n", CONTROL_TOPIC);
    }
    
    // 启动TCP服务器线程
    if (pthread_create(&tcp_tid, NULL, tcp_server_thread, NULL) != 0) {
        printf("TCP服务器线程创建失败\n");
        return -1;
    }
    
    printf("程序启动成功！\n");
    printf("- TCP服务器监听端口: %d\n", TCP_PORT);
    printf("- MQTT连接已建立\n");
    printf("- 等待STM32连接和小程序控制命令...\n");
    printf("========================================\n");
    
    // 主循环处理MQTT订阅数据
    while (1) {
        if (flags == 1) {
            flags = 0;
            
            // 解析收到的MQTT消息
            cJSON *root = cJSON_Parse(data);
            if (!root) {
                printf("MQTT消息JSON解析错误: %s\n", data);
                continue;
            }
            
            // 判断是测试消息还是控制命令
            cJSON *test_item = cJSON_GetObjectItem(root, "test");
            if (test_item) {
                printf("收到测试消息: test=%d\n", test_item->valueint);
            } else {
                // 处理控制命令
                handle_control_command(data);
            }
            
            cJSON_Delete(root);
        }
        usleep(100000); // 100ms延迟，减少CPU占用
    }
    
    return 0;
}
