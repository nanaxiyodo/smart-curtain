#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "MQTTClient.h"
#include <pthread.h>
#include "mqtt.h"
#include "parse_config.h"
#include "cJSON.h"

#define QOS 1
#define CLIENTID_PUB "LinuxToWin"



MQTTClient client;

volatile MQTTClient_deliveryToken deliveredtoken;
char data[1024] = {0};//保存接收到的数据
int flags=0;//标志用于判断有没有新数据到达


void delivered(void *context, MQTTClient_deliveryToken dt)
{
	//printf("Message with token value %d delivery confirmed\n", dt);
	deliveredtoken = dt;
}

int msgarrvd(void *context, char *topicName, int topicLen, MQTTClient_message *message)
{
	//订阅到的数据保存到数组data中
	memset(data,0,sizeof(data));//清空数据
	memcpy(data,message->payload,message->payloadlen);//拷贝数据到data中
	flags = 1;//设置标志位,表示新的订阅数据到达
	MQTTClient_freeMessage(&message);//释放消息
	MQTTClient_free(topicName);//释放topicName
	return 1;
}

void connlost(void *context, char *cause)
{
	printf("\nConnection lost\n");
	printf(" cause: %s\n", cause);
}

int mqtt_publish(const char *topic, char *msg)
{
	MQTTClient_message pubmsg = MQTTClient_message_initializer;
	MQTTClient_deliveryToken token;
	pubmsg.payload = msg;
	pubmsg.payloadlen = (int)strlen(msg);
	pubmsg.qos = QOS;
	pubmsg.retained = 0;
	return MQTTClient_publishMessage(client, topic, &pubmsg, &token);
}

void exit_mqtt()
{
	int rc;
	if ((rc = MQTTClient_disconnect(client, 10000)) != MQTTCLIENT_SUCCESS)
		printf("Failed to disconnect, return code %d\n", rc);

	MQTTClient_destroy(&client);
}
int mqtt_subscribe(const char *topic)
{
	return MQTTClient_subscribe(client, topic, QOS);
}

int mqtt_init()
{
	//解析conf文件中服务器的IP和端口号
	char uri[128] = {0};
	GetProfileString(DEF_CONF_FILE,"mqtt","uri",uri);	
	//设置MQTT连接的参数
	MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
	int rc;
	//MQTTClient_create(&client, ADDRESS, CLIENTID_PUB, MQTTCLIENT_PERSISTENCE_NONE, NULL);
	//创建一个用于连接服务器的MQTTClient对象
	MQTTClient_create(&client, uri, CLIENTID_PUB, MQTTCLIENT_PERSISTENCE_NONE, NULL);
	conn_opts.keepAliveInterval = 20;
	conn_opts.cleansession = 1;
	//设置MQTT相关回调函数
	//connlost当连接丢失时会被自动调用
	//msgarrvd当接收到消息时会被自动调用
	//delivered当消息被成功发布时会被自动调用
	MQTTClient_setCallbacks(client, NULL, connlost, msgarrvd, delivered);
	//连接MQTT服务器
	if ((rc = MQTTClient_connect(client, &conn_opts)) != MQTTCLIENT_SUCCESS)
	{
		printf("Failed to connect, return code %d\n", rc);
		return -1;
	}
	printf("mqtt connect success\n");

	return 0;
}
