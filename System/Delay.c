#include "stm32f10x.h"
#include "Delay.h"

volatile uint32_t g_Ticks = 0;

/**
  * @brief  初始化系统嘀嗒定时器（1ms中断）和 DWT 计数器
  */
void Tick_Init(void)
{
    // 配置 SysTick 产生 1ms 中断
    SysTick_Config(SystemCoreClock / 1000);
    
    // 初始化并启用 DWT 计数器用于微秒延迟
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

/**
  * @brief  获取当前系统毫秒滴答数
  */
uint32_t GetTick(void)
{
    return g_Ticks;
}

/**
  * @brief  微秒级延时（使用 DWT 周期计数器，不干扰 SysTick）
  * @param  xus 延时时长，范围：0~4294967295
  * @retval 无
  */
void Delay_us(uint32_t xus)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = xus * (SystemCoreClock / 1000000);
    while ((DWT->CYCCNT - start) < ticks);
}

/**
  * @brief  毫秒级延时（使用滴答计数器）
  * @param  xms 延时时长
  * @retval 无
  */
void Delay_ms(uint32_t xms)
{
    uint32_t start = GetTick();
    while ((GetTick() - start) < xms);
}
 
/**
  * @brief  秒级延时
  * @param  xs 延时时长
  * @retval 无
  */
void Delay_s(uint32_t xs)
{
    Delay_ms(xs * 1000);
} 
