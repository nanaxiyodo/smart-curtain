#include "motor_freertos.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"

/* 私有变量 ---------------------------------------------------------*/
// 28BYJ-48 4相5线步进电机的标准8步序列（半步驱动）
static const uint8_t step_sequence_8step[8] = {
    0x08,  // 1000 - 只有D相（IN4）
    0x0C,  // 1100 - C和D相（IN3+IN4）
    0x04,  // 0100 - 只有C相（IN3）
    0x06,  // 0110 - B和C相（IN2+IN3）
    0x02,  // 0010 - 只有B相（IN2）
    0x03,  // 0011 - A和B相（IN1+IN2）
    0x01,  // 0001 - 只有A相（IN1）
    0x09   // 1001 - A和D相（IN1+IN4）
};

// 4步序列（全步驱动，力矩更大，默认使用）
static const uint8_t step_sequence_4step[4] = {
    0x09,  // 1001 - A和D相
    0x0C,  // 1100 - C和D相
    0x06,  // 0110 - B和C相
    0x03   // 0011 - A和B相
};

// 电机状态结构
typedef struct {
    uint8_t current_seq;           // 当前步进序列位置
    Motor_StateTypeDef state;      // 当前状态
    Motor_DriveModeTypeDef mode;   // 驱动模式
} Motor_HandleTypeDef;

static Motor_HandleTypeDef motor = {0};

/* 私有函数声明 -----------------------------------------------------*/
static void Motor_Step(uint8_t step);
static void Motor_Set_Drive_Mode(Motor_DriveModeTypeDef mode);

/* 函数实现 ---------------------------------------------------------*/

/**
  * @brief  电机初始化（含GPIO初始化，无需CubeMX额外配置）
  */
void Motor_Init(void)
{
    // 1. 手动初始化 PA4-PA7 为推挽输出（避免CubeMX配置缺失）
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();  // 启用 GPIOA 时钟
    
    GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;  // 推挽输出（驱动电机必需）
    GPIO_InitStruct.Pull = GPIO_NOPULL;          // 无上下拉
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW; // 低速（稳定驱动）
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    
    // 2. 电机状态初始化
    Motor_Stop();
    motor.current_seq = 0;
    motor.state = MOTOR_IDLE;
    motor.mode = DRIVE_MODE_4STEP;  // 默认4步模式（力矩大，快速启动）
    
   // printf("[MOTOR] 28BYJ-48初始化完成！\n");
  //  printf("[MOTOR] 引脚：PA4(IN1)、PA5(IN2)、PA6(IN3)、PA7(IN4)\n");
   // printf("[MOTOR] 驱动模式：4步全步（力矩大），默认延迟：%dms\n", MOTOR_DEFAULT_DELAY);
}

/**
  * @brief  设置驱动模式
  */
static void Motor_Set_Drive_Mode(Motor_DriveModeTypeDef mode)
{
    motor.mode = mode;
  /*  if(mode == DRIVE_MODE_8STEP) {
        printf("[MOTOR] 切换为8步半步模式（精度高）\n");
    } else {
        printf("[MOTOR] 切换为4步全步模式（力矩大）\n");
    }*/
}

/**
  * @brief  执行单步驱动
  */
static void Motor_Step(uint8_t step)
{
    // 直接控制GPIO，匹配引脚定义
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, (step & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, (step & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, (step & 0x04) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, (step & 0x08) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/**
  * @brief  旋转指定步数（核心函数，优化无冗余打印）
  * @param  steps: 旋转步数（正数正转，负数反转）
  * @param  delay_ms: 步进延迟（3~8ms最佳）
  */
void Motor_Rotate_Steps(int32_t steps, uint16_t delay_ms)
{
    if(steps == 0) return;
    
    int8_t dir = (steps > 0) ? 1 : -1;
    uint32_t steps_to_move = (steps > 0) ? steps : -steps;
    uint8_t seq_length = (motor.mode == DRIVE_MODE_8STEP) ? 8 : 4;
    
    //printf("[MOTOR] 开始旋转：%s转%u步，延迟%dms\n", 
     //      dir>0 ? "正" : "反", steps_to_move, delay_ms);
    
    motor.state = MOTOR_RUNNING;
    
    for(uint32_t i = 0; i < steps_to_move; i++)
    {
        // 获取当前步序列
        uint8_t current_step = (motor.mode == DRIVE_MODE_8STEP) ? 
                              step_sequence_8step[motor.current_seq] : 
                              step_sequence_4step[motor.current_seq];
        
        // 执行步进
        Motor_Step(current_step);
        HAL_Delay(delay_ms);  // 核心延迟，已优化为快速启动
        
        // 更新序列位置
        if(dir > 0) {
            motor.current_seq++;
            if(motor.current_seq >= seq_length) motor.current_seq = 0;
        } else {
            motor.current_seq = (motor.current_seq == 0) ? seq_length - 1 : motor.current_seq - 1;
        }
    }
    
    // 旋转完成后停止
    Motor_Stop();
    motor.state = MOTOR_COMPLETED;
		
		HAL_Delay(100);  // 等待100ms让电源稳定

   // printf("[MOTOR] 旋转over！\n");
}

/**
  * @brief  旋转指定角度（按360度换算步数）
  */
void Motor_Rotate_Angle(float angle, uint16_t delay_ms)
{
    int32_t steps = (int32_t)(angle * MOTOR_STEPS_PER_REV / 360.0f);
  //  printf("[MOTOR] 旋转%.1f度 → 换算为%d步\n", angle, steps);
    Motor_Rotate_Steps(steps, delay_ms);
}

/**
  * @brief  停止电机（断电保护）
  */
void Motor_Stop(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET);
    
    if(motor.state == MOTOR_RUNNING) {
        motor.state = MOTOR_COMPLETED;
        //printf("[MOTOR] 电机已停止\n");
    }
}

/**
  * @brief  获取电机状态
  */
Motor_StateTypeDef Motor_GetState(void)
{
    return motor.state;
}

/**
  * @brief  28BYJ-48专用测试（慢速单步，验证接线）
  */
void Motor_Test_28BYJ48(void)
{
   // printf("\n=== 28BYJ-48 单步测试 ===\n");
    
    // 1. 8步模式测试（慢速，观察每一步动作）
    Motor_Set_Drive_Mode(DRIVE_MODE_8STEP);
    for(int i = 0; i < 16; i++) {
        uint8_t step = step_sequence_8step[i % 8];
     //   printf("  8步模式 - 第%2d步：0x%02X\n", i+1, step);
        Motor_Step(step);
        HAL_Delay(300);  // 300ms/步，肉眼可见每一步动作
    }
    Motor_Stop();
    HAL_Delay(1000);
    
    // 2. 4步模式测试（慢速）
    Motor_Set_Drive_Mode(DRIVE_MODE_4STEP);
    for(int i = 0; i < 8; i++) {
        uint8_t step = step_sequence_4step[i % 4];
       // printf("  4步模式 - 第%2d步：0x%02X\n", i+1, step);
        Motor_Step(step);
        HAL_Delay(300);
    }
    Motor_Stop();
   // printf("\n=== 单步测试完成 ===\n");
}

/**
  * @brief  快速驱动测试（实际使用场景）
  */
void Motor_Quick_Drive_Test(void)
{
    //printf("\n=== 快速驱动测试 ===\n");
    
    // 1. 4步模式正转（128步，5ms延迟，快速启动）
    Motor_Set_Drive_Mode(DRIVE_MODE_4STEP);
    Motor_Rotate_Steps(128, 5);
    HAL_Delay(1000);
    
    // 2. 4步模式反转（128步，5ms延迟）
    Motor_Rotate_Steps(-128, 5);
    HAL_Delay(1000);
    
    // 3. 旋转90度（验证角度换算）
    Motor_Rotate_Angle(90.0f, 5);
    HAL_Delay(1000);
    
    //printf("\n=== 快速测试完成 ===\n");
}

/**
  * @brief  光照控制专用驱动（窗帘联动）
  * @param  steps: 旋转步数（正数=打开窗帘，负数=关闭窗帘）
  */
void Motor_Light_Control(int32_t steps)
{
    // 统计窗帘累计步数（用于判断当前位置，避免超行程）
    static int32_t curtain_total_steps = 0;
    curtain_total_steps += steps;
    
    // 限制行程范围（0=全关，2048=全开，可按实际调整）
    if (curtain_total_steps < 0) {
        curtain_total_steps = 0;
        steps = 0; // 超出范围，停止动作
      //  printf("[窗帘] 已到全关位置，停止动作\n");
        return;
    }
    if (curtain_total_steps > 2048) {
        curtain_total_steps = 2048;
        steps = 0; // 超出范围，停止动作
    //    printf("[窗帘] 已到全开位置，停止动作\n");
        return;
    }
    
    // 打印窗帘动作日志
    if (steps > 0) {
        uint8_t open_percent = (curtain_total_steps * 100) / 2048;
     //   printf("[窗帘] 打开窗帘：正转 %d 步（当前打开 %d%%）\n", steps, open_percent);
    } else if (steps < 0) {
        uint8_t open_percent = (curtain_total_steps * 100) / 2048;
     //   printf("[窗帘] 关闭窗帘：反转 %d 步（当前打开 %d%%）\n", -steps, open_percent);
    } else {
        return; // 无动作
    }
    
    // 使用4步模式（力矩大，适合窗帘负载），延迟5ms（稳定不卡顿）
    Motor_Set_Drive_Mode(DRIVE_MODE_4STEP);
    Motor_Rotate_Steps(steps, 5);
}

/**
  * @brief  新增：获取窗帘当前打开百分比（给Qt界面反馈用）
  * @return 0~100：0=全关，100=全开
  */
uint8_t Curtain_Get_Open_Percent(void)
{
    static int32_t curtain_total_steps = 0;
    return (uint8_t)((curtain_total_steps * 100.0f) / 2048);
}

// motor_freertos.c
void Motor_Command_Parser(const char* cmd)
{
    if(strstr(cmd, "FORWARD:")) {
        char *ptr = strstr(cmd, "FORWARD:");
        ptr += 8;
        int32_t steps = atoi(ptr);
        if(steps > 0) {
            Motor_Rotate_Steps(steps, 5);
        } else {
            Motor_Rotate_Steps(256, 5);  // 默认步数
        }
    }
    else if(strstr(cmd, "REVERSE:")) {
        char *ptr = strstr(cmd, "REVERSE:");
        ptr += 8;
        int32_t steps = atoi(ptr);
        if(steps > 0) {
            Motor_Rotate_Steps(-steps, 5);
        } else {
            Motor_Rotate_Steps(-256, 5);  // 默认步数
        }
    }
    else if(strstr(cmd, "STOP")) {
        Motor_Stop();
    }
}
