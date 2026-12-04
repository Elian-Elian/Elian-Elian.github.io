/** @file ex06_tasks.c @brief 两个任务、静态参数和独立计数器。 */
#include "tutorial.h"

volatile uint32_t g_tutorial_error;
volatile uint32_t g_fast_count, g_slow_count;
static osThreadId_t Fast_Handle, Slow_Handle;

typedef struct
{
    uint32_t period_ms;
    volatile uint32_t *count;
} Struct_Worker_Parameter;

static const Struct_Worker_Parameter Fast_Parameter = {100U, &g_fast_count};
static const Struct_Worker_Parameter Slow_Parameter = {500U, &g_slow_count};

static void Worker_Task(void *argument)
{
    const Struct_Worker_Parameter *parameter = argument;
    for (;;)
    {
        ++*parameter->count;
        (void)osDelay(Tutorial_MsToTicks(parameter->period_ms));
    }
}

void Tutorial_Init(void)
{
    const osThreadAttr_t fast = {.name = "Fast", .stack_size = 1024U, .priority = osPriorityNormal};
    const osThreadAttr_t slow = {.name = "Slow", .stack_size = 1024U, .priority = osPriorityNormal};
    Fast_Handle = osThreadNew(Worker_Task, (void *)&Fast_Parameter, &fast);
    Slow_Handle = osThreadNew(Worker_Task, (void *)&Slow_Parameter, &slow);
    Tutorial_Require(Fast_Handle != NULL, 601U);
    Tutorial_Require(Slow_Handle != NULL, 602U);
}
