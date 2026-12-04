/**
 * @file tutorial.h
 * @brief CMSIS-RTOS V2 教学实验的公共声明；每次只编译一个 ex*.c。
 */
#ifndef TUTORIAL_H
#define TUTORIAL_H

#include <stdint.h>
#include <stddef.h>
#include "cmsis_os2.h"

#ifdef __cplusplus
extern "C" {
#endif

extern volatile uint32_t g_tutorial_error;
void Tutorial_Init(void);

/** 毫秒向上取整为 tick；零毫秒或零频率返回0，有限等待上限为INT32_MAX。 */
static inline uint32_t Tutorial_TicksFromMs(uint32_t ms, uint32_t frequency)
{
    uint64_t ticks = ((uint64_t)ms * frequency + 999U) / 1000U;
    return (ticks > INT32_MAX) ? INT32_MAX : (uint32_t)ticks;
}

static inline uint32_t Tutorial_MsToTicks(uint32_t ms)
{
    return Tutorial_TicksFromMs(ms, osKernelGetTickFreq());
}

/** 仅供初始化阶段使用：失败后停在这里，通过调试器读取错误码。 */
static inline void Tutorial_Require(int condition, uint32_t error)
{
    if (!condition)
    {
        g_tutorial_error = error;
        for (;;) {}
    }
}

#ifdef __cplusplus
}
#endif
#endif
