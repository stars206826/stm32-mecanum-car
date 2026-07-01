#include "stm32f10x.h"                  // Device header
#include "Motor.h"

void Motor_Init()
{
	//tim2 ��ʼ��
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0|GPIO_Pin_1|GPIO_Pin_2|GPIO_Pin_3;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);
	
	TIM_InternalClockConfig(TIM2);
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructure.TIM_Period = 1000-1;
	TIM_TimeBaseInitStructure.TIM_Prescaler = 72-1;  // 1kHz
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM2,&TIM_TimeBaseInitStructure);
	
	TIM_OCInitTypeDef TIM_OCInitStructure;
	TIM_OCStructInit(&TIM_OCInitStructure);
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStructure.TIM_Pulse =0;    //CCR
	TIM_OC1Init(TIM2,&TIM_OCInitStructure);
	TIM_OC2Init(TIM2,&TIM_OCInitStructure);
	TIM_OC3Init(TIM2,&TIM_OCInitStructure);
	TIM_OC4Init(TIM2,&TIM_OCInitStructure);
	
	TIM_Cmd(TIM2,ENABLE);
	
	//tim4��ʼ��
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6|GPIO_Pin_7|GPIO_Pin_8|GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB,&GPIO_InitStructure);
	
	TIM_InternalClockConfig(TIM4);
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructure.TIM_Period = 1000-1;
	TIM_TimeBaseInitStructure.TIM_Prescaler = 72-1;  // 1kHz
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM4,&TIM_TimeBaseInitStructure);
	
	TIM_OCStructInit(&TIM_OCInitStructure);
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStructure.TIM_Pulse =0;    //CCR
	TIM_OC1Init(TIM4,&TIM_OCInitStructure);
	TIM_OC2Init(TIM4,&TIM_OCInitStructure);
	TIM_OC3Init(TIM4,&TIM_OCInitStructure);
	TIM_OC4Init(TIM4,&TIM_OCInitStructure);
	
	TIM_Cmd(TIM4,ENABLE);
}

void Car_Stop()
{
	Motor1_SetSpeed(1,0);
	Motor2_SetSpeed(1,0);
	Motor3_SetSpeed(1,0);
	Motor4_SetSpeed(1,0);	
}

void Car_Forward(uint16_t Speed)
{
	Motor1_SetSpeed(1,Speed);
	Motor2_SetSpeed(1,Speed);
	Motor3_SetSpeed(1,Speed);
	Motor4_SetSpeed(1,Speed);
}

void Car_Backward(uint16_t Speed)
{
	Motor1_SetSpeed(0,Speed);
	Motor2_SetSpeed(0,Speed);
	Motor3_SetSpeed(0,Speed);
	Motor4_SetSpeed(0,Speed);
}

void Car_TurnLeft(uint16_t Speed)
{
	Motor1_SetSpeed(0,Speed);
	Motor2_SetSpeed(1,Speed);
	Motor3_SetSpeed(1,Speed);
	Motor4_SetSpeed(0,Speed);
}

void Car_TurnRight(uint16_t Speed)
{
	Motor1_SetSpeed(1,Speed);
	Motor2_SetSpeed(0,Speed);
	Motor3_SetSpeed(0,Speed);
	Motor4_SetSpeed(1,Speed);
}

void Car_TransLeft(uint16_t Speed)
{
	Motor1_SetSpeed(1,Speed);
	Motor2_SetSpeed(0,Speed);
	Motor3_SetSpeed(1,Speed);
	Motor4_SetSpeed(0,Speed);
}

void Car_TransRight(uint16_t Speed)
{
	Motor1_SetSpeed(0,Speed);
	Motor2_SetSpeed(1,Speed);
	Motor3_SetSpeed(0,Speed);
	Motor4_SetSpeed(1,Speed);
}

// 斜向移动函数 - 麦轮万向平移演示
// Motor1=左后, Motor2=右后, Motor3=右前, Motor4=左前

// 左前斜移：左前停，右后停，左后前进，右前前进
void Car_DiagFL(uint16_t Speed)
{
	Motor1_SetSpeed(1, Speed);  // 左后前进
	Motor2_SetSpeed(1, 0);      // 右后停
	Motor3_SetSpeed(1, Speed);  // 右前前进
	Motor4_SetSpeed(1, 0);      // 左前停
}

// 右前斜移：左后停，右前停，左前前进，右后前进
void Car_DiagFR(uint16_t Speed)
{
	Motor1_SetSpeed(1, 0);      // 左后停
	Motor2_SetSpeed(1, Speed);  // 右后前进
	Motor3_SetSpeed(1, 0);      // 右前停
	Motor4_SetSpeed(1, Speed);  // 左前前进
}

// 左后斜移：左后停，右前停，左前后退，右后后退
void Car_DiagBL(uint16_t Speed)
{
	Motor1_SetSpeed(1, 0);      // 左后停
	Motor2_SetSpeed(0, Speed);  // 右后后退
	Motor3_SetSpeed(1, 0);      // 右前停
	Motor4_SetSpeed(0, Speed);  // 左前后退
}

// 右后斜移：左前停，右后停，左后后退，右前后退
void Car_DiagBR(uint16_t Speed)
{
	Motor1_SetSpeed(0, Speed);  // 左后后退
	Motor2_SetSpeed(1, 0);      // 右后停
	Motor3_SetSpeed(0, Speed);  // 右前后退
	Motor4_SetSpeed(1, 0);      // 左前停
}

/*****************************************************/
//  PA0->TIM2_CH1->MOTOR1A->Backward
//  PA1->TIM2_CH2->MOTOR1B->Forward
//motor1 ��ת����Ϊ�Ӿ��ϵķ�ת ��Dir = 0;
void Motor1_SetSpeed(uint8_t Dir, uint16_t Speed)
{
	if (Speed>=1000) Speed = 1000;
	if (Dir)
	{
		TIM_SetCompare2(TIM2,0);
		TIM_SetCompare1(TIM2,Speed);	
	}
	else if (!Dir)
	{
		TIM_SetCompare1(TIM2,0);
		TIM_SetCompare2(TIM2,Speed);
	}
}

//  PA2->TIM2_CH3->MOTOR2A->Backward
//  PA3->TIM2_CH4->MOTOR2B->Forward
// motor2 ��ת����Ϊ�Ӿ��ϵ���ת ��DIR = 1��
void Motor2_SetSpeed(uint8_t Dir, uint16_t Speed)
{
	if (Speed>=1000) Speed = 1000;
	if (Dir)
	{
		TIM_SetCompare3(TIM2,0);
		TIM_SetCompare4(TIM2,Speed);		
	}
	else if (!Dir)
	{
		TIM_SetCompare4(TIM2,0);
		TIM_SetCompare3(TIM2,Speed);		
	}
}

//  PB6->TIM4_CH1->MOTOTR3A(OUT4A)->Backward
//  PB7->TIM4_CH2->MOTOTR3B(OUT4B)->Forward
// motor3 ��ת����Ϊ�Ӿ��ϵ���ת ��DIR = 1��
void Motor3_SetSpeed(uint8_t Dir, uint16_t Speed)
{
	if (Speed>=1000) Speed = 1000;
	if (Dir)
	{
		TIM_SetCompare1(TIM4,0);
		TIM_SetCompare2(TIM4,Speed);	
	}
	else if (!Dir)
	{
		TIM_SetCompare2(TIM4,0);
		TIM_SetCompare1(TIM4,Speed);		
	}	
}

//  PB8->TIM4_CH3->MOTOR4A(OUT3A)->Backward
//  PB9->TIM4_CH4->MOTOR4B(OUT3B)->Forward
// MOtor4 ��ת���Ӿ��ϵķ�ת ��DIR  = 0��
void Motor4_SetSpeed(uint8_t Dir, uint16_t Speed)
{
	if (Speed>=1000) Speed = 1000;
	if (Dir)
	{
		TIM_SetCompare4(TIM4,0);
		TIM_SetCompare3(TIM4,Speed);		
	}
	else if (!Dir)
	{
		TIM_SetCompare3(TIM4,0);
		TIM_SetCompare4(TIM4,Speed);		
	}	
}
