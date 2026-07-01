#include "stm32f10x.h"
#include "ModeManager.h"
#include "Motor.h"

// 当前工作模式
static CarMode_t currentMode = MODE_MANUAL;

// 模式名称字符串
static const char* modeNames[] = {
    "Manual",   // 手动遥控
    "Follow",   // 跟随
    "Avoid",    // 避障
    "Track"     // 寻迹
};

/**
 * @brief 初始化模式管理器，默认为手动遥控模式
 */
void ModeManager_Init(void)
{
    currentMode = MODE_MANUAL;
}

/**
 * @brief 设置工作模式
 * @param mode 目标模式
 */
void ModeManager_SetMode(CarMode_t mode)
{
    // 切换前先停止小车
    Car_Stop();
    
    // 设置新模式
    if (mode <= MODE_TRACK)
    {
        currentMode = mode;
    }
}

/**
 * @brief 获取当前工作模式
 * @return 当前模式
 */
CarMode_t ModeManager_GetMode(void)
{
    return currentMode;
}

/**
 * @brief 获取当前模式的名称字符串
 * @return 模式名称
 */
const char* ModeManager_GetModeName(void)
{
    return modeNames[currentMode];
}
