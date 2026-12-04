/** @file ex07_schedule.c @brief 高优先级任务也必须阻塞，低优先级才有机会运行。 */
#include "tutorial.h"

volatile uint32_t g_tutorial_error;
volatile uint32_t g_high_count, g_low_count;
/* 仅在调试实验中设为1；会故意使低优先级任务和空闲任务饥饿。 */
volatile uint32_t g_starve_low;

static void High_Task(void *argument)
{
    (void)argument;
    for (;;)
    {
        ++g_high_count;
        if (g_starve_low == 0U)
        {
            (void)osDelay(Tutorial_MsToTicks(10U));
        }
    }
}

static void Low_Task(void *argument)
{
    (void)argument;
    for (;;)
    {
        ++g_low_count;
        (void)osDelay(Tutorial_MsToTicks(10U));
    }
}

void Tutorial_Init(void)
{
    const osThreadAttr_t high = {.name = "High", .stack_size = 1024U, .priority = osPriorityAboveNormal};
    const osThreadAttr_t low = {.name = "Low", .stack_size = 1024U, .priority = osPriorityBelowNormal};
    Tutorial_Require(osThreadNew(High_Task, NULL, &high) != NULL, 701U);
    Tutorial_Require(osThreadNew(Low_Task, NULL, &low) != NULL, 702U);
}
