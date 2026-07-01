#ifndef _TRACKSENSOR_H_
#define _TRACKSENSOR_H_

#include "stm32f10x.h"

// 传感器状态结构体
// S1(PB1)-左外侧, S2(PB0)-左内侧, S3(PB4)-右内侧, S4(PB5)-右外侧
// 检测到黑线=0, 未检测到=1
typedef struct {
    uint8_t S1;     // 左外侧传感器 PB1
    uint8_t S2;     // 左内侧传感器 PB0
    uint8_t S3;     // 右内侧传感器 PB4
    uint8_t S4;     // 右外侧传感器 PB5
} TrackSensorState_t;

// 寻迹传感器接口
void TrackSensor_Init(void);                        // 初始化传感器GPIO
void TrackSensor_Read(TrackSensorState_t* state);   // 读取传感器状态

#endif
