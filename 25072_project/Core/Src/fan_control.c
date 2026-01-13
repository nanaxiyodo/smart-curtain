/* fan_control.c */
#include "fan_control.h"

#define FAN_TIM_CHANNEL TIM_CHANNEL_1
#define FAN_MIN_SPEED 20   // 最低速度20%，防止停转
#define FAN_MAX_SPEED 100

static uint8_t fan_speed = 0;
static uint8_t fan_state = 0;

// 初始化风扇
void Fan_Init(void)
{
    // 启动PWM
    HAL_TIM_PWM_Start(&htim3, FAN_TIM_CHANNEL);
    
    // 初始关闭
    __HAL_TIM_SET_COMPARE(&htim3, FAN_TIM_CHANNEL, 0);
    fan_speed = 0;
    fan_state = 0;
    
   // printf("[FAN] 初始化完成 (PC6 - TIM3_CH1)\n");
}

// 设置风扇速度 (0-100%)
void Fan_Set_Speed(uint8_t speed)
{
    if(speed > 100) speed = 100;
    
    // 计算比较值
    uint32_t arr = __HAL_TIM_GET_AUTORELOAD(&htim3);
    uint32_t ccr = 0;
    
    if(speed > 0) {
        // 确保最小速度
        if(speed < FAN_MIN_SPEED) speed = FAN_MIN_SPEED;
        ccr = (arr * speed) / 100;
        fan_state = 1;
    } else {
        ccr = 0;
        fan_state = 0;
    }
    
    __HAL_TIM_SET_COMPARE(&htim3, FAN_TIM_CHANNEL, ccr);
    fan_speed = speed;
    
    printf("[FAN] 速度: %d%% (CCR=%u)\n", speed, ccr);
}

// 风扇开（默认50%速度）
void Fan_On(void)
{
    Fan_Set_Speed(50);
    printf("[FAN] 开启\n");
}

// 风扇关
void Fan_Off(void)
{
    Fan_Set_Speed(0);
    printf("[FAN] 关闭\n");
}

// 获取当前速度
uint8_t Fan_Get_Speed(void)
{
    return fan_speed;
}

// 风扇切换
void Fan_Toggle(void)
{
    if(fan_state) {
        Fan_Off();
    } else {
        Fan_On();
    }
}