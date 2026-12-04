/** @file ex09_pool.c @brief 固定块内存池：申请两个块，第三次失败，再归还。 */
#include "tutorial.h"

volatile uint32_t g_tutorial_error;
volatile uint32_t g_pool_full_count, g_pool_cycle_count;
static osMemoryPoolId_t Pool_Handle;

static void Pool_Task(void *argument)
{
    (void)argument;
    for (;;)
    {
        void *first = osMemoryPoolAlloc(Pool_Handle, 0U);
        void *second = osMemoryPoolAlloc(Pool_Handle, 0U);
        void *third = osMemoryPoolAlloc(Pool_Handle, 0U);
        if ((first != NULL) && (second != NULL) && (third == NULL)) ++g_pool_full_count;
        if (first != NULL) (void)osMemoryPoolFree(Pool_Handle, first);
        if (second != NULL) (void)osMemoryPoolFree(Pool_Handle, second);
        if (third != NULL) (void)osMemoryPoolFree(Pool_Handle, third);
        ++g_pool_cycle_count;
        (void)osDelay(Tutorial_MsToTicks(100U));
    }
}

void Tutorial_Init(void)
{
    const osThreadAttr_t attr = {.name = "Pool", .stack_size = 1024U, .priority = osPriorityNormal};
    Pool_Handle = osMemoryPoolNew(2U, 32U, NULL);
    Tutorial_Require(Pool_Handle != NULL, 911U);
    Tutorial_Require(osThreadNew(Pool_Task, NULL, &attr) != NULL, 912U);
}
