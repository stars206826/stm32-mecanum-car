/**
 * @brief 电机测试程序
 * 用于测试 Motor1~Motor4 分别对应哪个轮子
 * 
 * 使用方法：
 * 1. 将此文件的 main 函数替换原 main.c 中的 main 函数
 * 2. 编译下载后观察哪个轮子在转
 * 3. 每个电机转2秒，然后停1秒，依次测试
 */

#include "stm32f10x.h"
#include "Delay.h"
#include "Motor.h"
#include "OLED.h"

int main(void)
{
    // 系统初始化
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    
    // 初始化电机和OLED
    Motor_Init();
    OLED_Init();
    
    OLED_Clear();
    OLED_ShowString(1, 1, "Motor Test");
    OLED_ShowString(2, 1, "Watch wheels!");
    
    Delay_ms(2000);
    
    while(1)
    {
        // ========== 测试 Motor1 ==========
        OLED_Clear();
        OLED_ShowString(1, 1, "Testing Motor1");
        OLED_ShowString(2, 1, "Which wheel?");
        Motor1_SetSpeed(1, 300);  // 正转
        Delay_ms(2000);
        Motor1_SetSpeed(1, 0);    // 停止
        Delay_ms(1000);
        
        // ========== 测试 Motor2 ==========
        OLED_Clear();
        OLED_ShowString(1, 1, "Testing Motor2");
        OLED_ShowString(2, 1, "Which wheel?");
        Motor2_SetSpeed(1, 300);  // 正转
        Delay_ms(2000);
        Motor2_SetSpeed(1, 0);    // 停止
        Delay_ms(1000);
        
        // ========== 测试 Motor3 ==========
        OLED_Clear();
        OLED_ShowString(1, 1, "Testing Motor3");
        OLED_ShowString(2, 1, "Which wheel?");
        Motor3_SetSpeed(1, 300);  // 正转
        Delay_ms(2000);
        Motor3_SetSpeed(1, 0);    // 停止
        Delay_ms(1000);
        
        // ========== 测试 Motor4 ==========
        OLED_Clear();
        OLED_ShowString(1, 1, "Testing Motor4");
        OLED_ShowString(2, 1, "Which wheel?");
        Motor4_SetSpeed(1, 300);  // 正转
        Delay_ms(2000);
        Motor4_SetSpeed(1, 0);    // 停止
        Delay_ms(1000);
        
        // ========== 全部测试完成 ==========
        OLED_Clear();
        OLED_ShowString(1, 1, "Test Complete!");
        OLED_ShowString(2, 1, "Restart in 3s");
        Delay_ms(3000);
    }
}
