/* led_control.c */
#include "led_control.h"

static uint8_t led_state = 0;

// LED初始化
void LED_Init(void)
{
    // PC13在CubeMX中已配置为输出
    // 初始关闭LED（STM32的PC13 LED是低电平亮）
    HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET);
    led_state = 0;
    
    //printf("[LED] 初始化完成 (PC13)\n");
}

// LED开
void LED_Off(void)
{
    HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_RESET);  // 低电平亮
    led_state = 1;
    printf("[LED] 开启\n");
}

// LED关
void LED_On(void)
{
    HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET);    // 高电平灭
    led_state = 0;
    printf("[LED] 关闭\n");
}

// LED翻转
void LED_Toggle(void)
{
    HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
    led_state = !led_state;
    printf("[LED] 翻转 -> %s\n", led_state ? "开" : "关");
}

// 获取LED状态
uint8_t LED_Get_State(void)
{
    return led_state;
}