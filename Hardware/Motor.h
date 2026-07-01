#ifndef _MOTOR_H_
#define _MOTOR_H_

void Motor_Init(void);
void Car_Stop(void);
void Car_Forward(uint16_t Speed);
void Car_Backward(uint16_t Speed);
void Car_TurnLeft(uint16_t Speed);
void Car_TurnRight(uint16_t Speed);
void Car_TransLeft(uint16_t Speed);
void Car_TransRight(uint16_t Speed);
void Car_DiagFL(uint16_t Speed);    // 左前斜移
void Car_DiagFR(uint16_t Speed);    // 右前斜移
void Car_DiagBL(uint16_t Speed);    // 左后斜移
void Car_DiagBR(uint16_t Speed);    // 右后斜移
void Motor1_SetSpeed(uint8_t Dir, uint16_t Speed);
void Motor2_SetSpeed(uint8_t Dir, uint16_t Speed);
void Motor3_SetSpeed(uint8_t Dir, uint16_t Speed);
void Motor4_SetSpeed(uint8_t Dir, uint16_t Speed);
#endif

