/** @file ex11_semaphore.c @brief 初始为0的二进制信号量：通知合并与超时。 */
#include "tutorial.h"

volatile uint32_t g_tutorial_error;
volatile uint32_t g_release_count, g_merge_count, g_acquire_count, g_timeout_count, g_sem_error_count;
volatile uint32_t g_pause_producer;
static osSemaphoreId_t Semaphore_Handle;

static void Producer_Task(void *argument)
{
    (void)argument;
    for (;;)
    {
        if (g_pause_producer == 0U)
        {
            /* 连续释放两次，tick仍可能引起切换；不假定精确合并次数。 */
            for (uint32_t i = 0U; i < 2U; ++i)
            {
                osStatus_t status = osSemaphoreRelease(Semaphore_Handle);
                if (status == osOK) ++g_release_count;
                else if (status == osErrorResource) ++g_merge_count;
                else ++g_sem_error_count;
            }
        }
        (void)osDelay(Tutorial_MsToTicks(100U));
    }
}

static void Consumer_Task(void *argument)
{
    (void)argument;
    for (;;)
    {
        osStatus_t status = osSemaphoreAcquire(Semaphore_Handle, Tutorial_MsToTicks(250U));
        if (status == osOK) ++g_acquire_count;
        else if (status == osErrorTimeout) ++g_timeout_count;
        else ++g_sem_error_count;
    }
}

void Tutorial_Init(void)
{
    const osThreadAttr_t attr = {.name = "Semaphore", .stack_size = 1024U, .priority = osPriorityNormal};
    Semaphore_Handle = osSemaphoreNew(1U, 0U, NULL);
    Tutorial_Require(Semaphore_Handle != NULL, 1101U);
    Tutorial_Require(osThreadNew(Producer_Task, NULL, &attr) != NULL, 1102U);
    Tutorial_Require(osThreadNew(Consumer_Task, NULL, &attr) != NULL, 1103U);
}
