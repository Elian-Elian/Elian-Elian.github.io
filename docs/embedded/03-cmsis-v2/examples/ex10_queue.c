/** @file ex10_queue.c @brief 结构体按值入队；慢消费者展示队列满。 */
#include "tutorial.h"

typedef struct { uint32_t sequence; uint32_t tick; } Struct_Message;
volatile uint32_t g_tutorial_error;
volatile uint32_t g_sent_count, g_received_count, g_queue_full_count, g_queue_error_count;
volatile uint32_t g_last_sequence, g_consumer_delay_ms = 300U;
static osMessageQueueId_t Queue_Handle;

static void Producer_Task(void *argument)
{
    (void)argument;
    Struct_Message message = {0U, 0U};
    for (;;)
    {
        message.tick = osKernelGetTickCount();
        osStatus_t status = osMessageQueuePut(Queue_Handle, &message, 0U, 0U);
        if (status == osOK) ++g_sent_count;
        else if (status == osErrorResource) ++g_queue_full_count;
        else ++g_queue_error_count;
        ++message.sequence; /* 递增的是尝试发送编号，因此丢弃后会出现跳号。 */
        (void)osDelay(Tutorial_MsToTicks(100U));
    }
}

static void Consumer_Task(void *argument)
{
    (void)argument;
    Struct_Message message;
    for (;;)
    {
        if (osMessageQueueGet(Queue_Handle, &message, NULL, osWaitForever) == osOK)
        {
            ++g_received_count;
            g_last_sequence = message.sequence;
        }
        else ++g_queue_error_count;
        uint32_t delay = g_consumer_delay_ms;
        if (delay > 1000U) delay = 1000U;
        if (delay != 0U) (void)osDelay(Tutorial_MsToTicks(delay));
    }
}

void Tutorial_Init(void)
{
    const osThreadAttr_t attr = {.name = "Queue", .stack_size = 1024U, .priority = osPriorityNormal};
    Queue_Handle = osMessageQueueNew(4U, sizeof(Struct_Message), NULL);
    Tutorial_Require(Queue_Handle != NULL, 1001U);
    Tutorial_Require(osThreadNew(Producer_Task, NULL, &attr) != NULL, 1002U);
    Tutorial_Require(osThreadNew(Consumer_Task, NULL, &attr) != NULL, 1003U);
}
