/** @file ex14_timer.c @brief 软件定时器只发信号，耗时操作交给任务。 */
#include "tutorial.h"

volatile uint32_t g_tutorial_error;
volatile uint32_t g_periodic_callback_count, g_once_callback_count, g_timer_work_count, g_timer_error_count;
static osTimerId_t Periodic_Handle, Once_Handle;
static osSemaphoreId_t Work_Handle;

static void Periodic_Callback(void *argument)
{
    (void)argument;
    ++g_periodic_callback_count;
    if (osSemaphoreRelease(Work_Handle) != osOK) ++g_timer_error_count;
}

static void Once_Callback(void *argument)
{
    (void)argument;
    ++g_once_callback_count;
}

static void Timer_Work_Task(void *argument)
{
    (void)argument;
    /* 在调度启动后启动定时器，便于解释回调的真实执行上下文。 */
    if (osTimerStart(Periodic_Handle, Tutorial_MsToTicks(100U)) != osOK) ++g_timer_error_count;
    if (osTimerStart(Once_Handle, Tutorial_MsToTicks(500U)) != osOK) ++g_timer_error_count;
    for (;;)
    {
        if (osSemaphoreAcquire(Work_Handle, osWaitForever) == osOK) ++g_timer_work_count;
        else ++g_timer_error_count;
    }
}

void Tutorial_Init(void)
{
    const osThreadAttr_t attr = {.name = "TimerWork", .stack_size = 1024U, .priority = osPriorityNormal};
    Work_Handle = osSemaphoreNew(1U, 0U, NULL);
    Tutorial_Require(Work_Handle != NULL, 1401U);
    Periodic_Handle = osTimerNew(Periodic_Callback, osTimerPeriodic, NULL, NULL);
    Once_Handle = osTimerNew(Once_Callback, osTimerOnce, NULL, NULL);
    Tutorial_Require(Periodic_Handle != NULL, 1402U);
    Tutorial_Require(Once_Handle != NULL, 1403U);
    Tutorial_Require(osThreadNew(Timer_Work_Task, NULL, &attr) != NULL, 1404U);
}
