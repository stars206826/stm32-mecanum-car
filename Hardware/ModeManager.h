#ifndef _MODEMANAGER_H_
#define _MODEMANAGER_H_

#include "stm32f10x.h"

// 工作模式枚举
typedef enum {
    MODE_MANUAL = 0,    // 手动遥控模式
    MODE_FOLLOW,        // 跟随模式
    MODE_AVOID,         // 避障模式
    MODE_TRACK          // 寻迹模式
} CarMode_t;

// 模式管理器接口
void ModeManager_Init(void);                    // 初始化，默认手动模式
void ModeManager_SetMode(CarMode_t mode);       // 设置工作模式
CarMode_t ModeManager_GetMode(void);            // 获取当前模式
const char* ModeManager_GetModeName(void);      // 获取模式名称字符串

#endif
