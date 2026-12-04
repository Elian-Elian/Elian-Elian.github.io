/** @file ex13_flags.c @brief 先线程标志，再等待两个事件标志。 */
#include "tutorial.h"

#define FLAG_SAMPLE 0x01U
#define FLAG_A 0x01U
#define FLAG_B 0x02U

volatile uint32_t g_tutorial_error;
volatile uint32_t g_thread_wake_count, g_event_wake_count, g_flag_error_count;
volatile uint32_t g_skip_b;
static osThreadId_t Receiver_Handle;
static osEventFlagsId_t Event_Handle;

static void Receiver_Task(void *argument)
{
    (void)argument;
    for (;;)
    {
        uint32_t flags = osThreadFlagsWait(FLAG_SAMPLE, osFlagsWaitAny, osWaitForever);
        if ((flags & osFlagsError) != 0U) { ++g_flag_error_count; continue; }
        ++g_thread_wake_count;
        flags = osEventFlagsWait(Event_Handle, FLAG_A | FLAG_B, osFlagsWaitAll, Tutorial_MsToTicks(500U));
        if ((flags & osFlagsError) != 0U) ++g_flag_error_count;
        else ++g_event_wake_count;
    }
}

static void Sender_Task(void *argument)
{
    (void)argument;
    for (;;)
    {
        if ((osThreadFlagsSet(Receiver_Handle, FLAG_SAMPLE) & osFlagsError) != 0U) ++g_flag_error_count;
        if ((osEventFlagsSet(Event_Handle, FLAG_A) & osFlagsError) != 0U) ++g_flag_error_count;
        (void)osDelay(Tutorial_MsToTicks(100U));
        if (g_skip_b == 0U)
        {
            if ((osEventFlagsSet(Event_Handle, FLAG_B) & osFlagsError) != 0U) ++g_flag_error_count;
        }
        (void)osDelay(Tutorial_MsToTicks(600U));
    }
}

void Tutorial_Init(void)
{
    const osThreadAttr_t receiver = {.name = "FlagWait", .stack_size = 1024U, .priority = osPriorityAboveNormal};
    const osThreadAttr_t sender = {.name = "FlagSet", .stack_size = 1024U, .priority = osPriorityNormal};
    Event_Handle = osEventFlagsNew(NULL);
    Tutorial_Require(Event_Handle != NULL, 1301U);
    Receiver_Handle = osThreadNew(Receiver_Task, NULL, &receiver);
    Tutorial_Require(Receiver_Handle != NULL, 1302U);
    Tutorial_Require(osThreadNew(Sender_Task, NULL, &sender) != NULL, 1303U);
}
