#include "stm32f10x.h"                  // Device header

// 按键状态记录，用于非阻塞检测
static uint8_t Key_LastState[4] = {1, 1, 1, 1};  // 上次状态(1=松开)
static uint8_t Key_StableCount[4] = {0, 0, 0, 0}; // 消抖计数

void Key_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1|GPIO_Pin_4|GPIO_Pin_5;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
}

// 非阻塞按键检测，需在主循环中频繁调用
uint8_t Key_GetNum(void)
{
	uint8_t KeyNum = 0;
	uint8_t CurrentState[4];
	uint16_t Pins[4] = {GPIO_Pin_0, GPIO_Pin_1, GPIO_Pin_4, GPIO_Pin_5};
	uint8_t i;
	
	// 读取当前状态
	for (i = 0; i < 4; i++)
	{
		CurrentState[i] = GPIO_ReadInputDataBit(GPIOB, Pins[i]);
	}
	
	// 检测按键（松开时触发）
	for (i = 0; i < 4; i++)
	{
		if (CurrentState[i] != Key_LastState[i])
		{
			Key_StableCount[i]++;
			if (Key_StableCount[i] >= 3)  // 约3次循环消抖
			{
				Key_StableCount[i] = 0;
				if (CurrentState[i] == 1 && Key_LastState[i] == 0)
				{
					// 松开瞬间触发
					KeyNum = i + 1;
				}
				Key_LastState[i] = CurrentState[i];
			}
		}
		else
		{
			Key_StableCount[i] = 0;
		}
	}
	
	return KeyNum;
}
