/** @file ex09_static.c @brief 静态创建任务；控制块类型依赖FreeRTOS后端。 */
#include "tutorial.h"
#include "FreeRTOS.h"
#include "task.h"

volatile uint32_t g_tutorial_error;
volatile uint32_t g_static_count, g_stack_free_bytes;
static StaticTask_t Worker_Control_Block;
_Alignas(8) static StackType_t Worker_Stack[256];

static void Static_Task(void *argument)
{
    (void)argument;
    for (;;)
    {
        ++g_static_count;
        g_stack_free_bytes = osThreadGetStackSpace(osThreadGetId());
        (void)osDelay(Tutorial_MsToTicks(100U));
    }
}

void Tutorial_Init(void)
{
    const osThreadAttr_t attr = {
        .name = "Static", .cb_mem = &Worker_Control_Block, .cb_size = sizeof(Worker_Control_Block),
        .stack_mem = Worker_Stack, .stack_size = sizeof(Worker_Stack), .priority = osPriorityNormal
    };
    Tutorial_Require(osThreadNew(Static_Task, NULL, &attr) != NULL, 901U);
}
