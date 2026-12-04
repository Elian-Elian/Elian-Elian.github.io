/** @file ex12_mutex.c @brief 两个任务在锁内共同维护一对数据。 */
#include "tutorial.h"

volatile uint32_t g_tutorial_error;
volatile uint32_t g_pair_value, g_pair_inverse = UINT32_MAX;
volatile uint32_t g_mutex_mismatch, g_mutex_error_count;
static osMutexId_t Mutex_Handle;

static void Writer_Task(void *argument)
{
    (void)argument;
    for (;;)
    {
        if (osMutexAcquire(Mutex_Handle, Tutorial_MsToTicks(100U)) == osOK)
        {
            /* 所有任务都按同一规则持锁后，检查与更新才组成一个不可交错的操作。 */
            if (g_pair_inverse != ~g_pair_value) ++g_mutex_mismatch;
            ++g_pair_value;
            g_pair_inverse = ~g_pair_value;
            if (osMutexRelease(Mutex_Handle) != osOK) ++g_mutex_error_count;
        }
        else ++g_mutex_error_count;
        (void)osDelay(Tutorial_MsToTicks(10U));
    }
}

void Tutorial_Init(void)
{
    const osMutexAttr_t mutex = {.name = "Pair", .attr_bits = osMutexPrioInherit};
    const osThreadAttr_t thread = {.name = "Writer", .stack_size = 1024U, .priority = osPriorityNormal};
    Mutex_Handle = osMutexNew(&mutex);
    Tutorial_Require(Mutex_Handle != NULL, 1201U);
    Tutorial_Require(osThreadNew(Writer_Task, NULL, &thread) != NULL, 1202U);
    Tutorial_Require(osThreadNew(Writer_Task, NULL, &thread) != NULL, 1203U);
}
