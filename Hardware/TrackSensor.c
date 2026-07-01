#include "stm32f10x.h"
#include "TrackSensor.h"

/**
 * @brief 初始化寻迹传感器GPIO
 * S1-PB1, S2-PB0, S3-PB4, S4-PB5
 * 配置为上拉输入模式
 */
void TrackSensor_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);
    
    // 禁用JTAG，释放PB4
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);
    
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;   // 上拉输入
    GPIO_Init(GPIOB, &GPIO_InitStructure);
}

/**
 * @brief 读取四路寻迹传感器状态
 * @param state 传感器状态结构体指针
 * 检测到黑线返回0，未检测到返回1
 */
void TrackSensor_Read(TrackSensorState_t* state)
{
    state->S1 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1);   // 左外侧
    state->S2 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_0);   // 左内侧
    state->S3 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_4);   // 右内侧
    state->S4 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_5);   // 右外侧
}
