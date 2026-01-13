#ifndef __MQTT_SMART_H_
#define __MQTT_SMART_H_

int mqtt_init();
void exit_mqtt();
int mqtt_subscribe(const char*topic);
int mqtt_publish(const char *topic, char *msg);

// 新增TCP服务器函数
int tcp_server_init(int port);
void tcp_server_cleanup();
void* tcp_server_thread(void* arg);

#endif
