/** @file ex08_periodic.c @brief 10ms绝对周期；超期后重新定相，不连续追赶。 */
#include "tutorial.h"

volatile uint32_t g_tutorial_error;
volatile uint32_t g_cycle_count, g_overrun_count, g_delay_error_count;
volatile uint32_t g_last_release_tick, g_extra_work_ms;

static void Periodic_Task(void *argument)
{
    (void)argument;
    const uint32_t period = Tutorial_MsToTicks(10U);
    uint32_t next = osKernelGetTickCount();
    for (;;)
    {
        g_last_release_tick = osKernelGetTickCount();
        ++g_cycle_count;
        uint32_t extra = g_extra_work_ms;
        if (extra > 1000U) extra = 1000U;
        /* 用阻塞延时模拟处理超时；这不代表测得了实际CPU执行时间。 */
        if (extra != 0U) (void)osDelay(Tutorial_MsToTicks(extra));
        next += period;
        uint32_t now = osKernelGetTickCount();
        uint32_t remaining = next - now;
        if ((remaining == 0U) || (remaining > INT32_MAX))
        {
            ++g_overrun_count;
            next = now + period;
        }
        if (osDelayUntil(next) != osOK)
        {
            /* 检查后仍可能跨过deadline；让出一个tick，再以当前时间定相。 */
            ++g_delay_error_count;
            (void)osDelay(1U);
            next = osKernelGetTickCount();
        }
    }
}

void Tutorial_Init(void)
{
    const osThreadAttr_t attr = {.name = "Periodic", .stack_size = 1024U, .priority = osPriorityNormal};
    Tutorial_Require(Tutorial_MsToTicks(10U) != 0U, 801U);
    Tutorial_Require(osThreadNew(Periodic_Task, NULL, &attr) != NULL, 802U);
}
