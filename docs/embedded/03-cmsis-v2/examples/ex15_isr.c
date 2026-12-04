/** @file ex15_isr.c @brief 由选定的HAL中断回调调用，不在这里定义IRQ处理函数。 */
#include "tutorial.h"

volatile uint32_t g_tutorial_error;
volatile uint32_t g_irq_received, g_irq_dropped, g_irq_consumed;
volatile uint32_t g_irq_ready;
static osMessageQueueId_t Interrupt_Queue;

/* 此声明也应放入调用方可见的头文件或USER CODE声明区。 */
void Tutorial_NotifyFromISR(uint32_t value);

void Tutorial_NotifyFromISR(uint32_t value)
{
    if (g_irq_ready == 0U) return;
    ++g_irq_received;
    /* CMSIS_V2内部识别ISR；不另写FromISR后缀，也不手工重复请求调度。 */
    if (osMessageQueuePut(Interrupt_Queue, &value, 0U, 0U) != osOK) ++g_irq_dropped;
}

static void Interrupt_Task(void *argument)
{
    (void)argument;
    uint32_t value;
    g_irq_ready = 1U; /* 直到调度真正运行才接收；此前的硬件事件被忽略。 */
    for (;;)
    {
        if (osMessageQueueGet(Interrupt_Queue, &value, NULL, osWaitForever) == osOK)
        {
            (void)value;
            ++g_irq_consumed;
        }
    }
}

void Tutorial_Init(void)
{
    const osThreadAttr_t attr = {.name = "IRQWork", .stack_size = 1024U, .priority = osPriorityNormal};
    Interrupt_Queue = osMessageQueueNew(8U, sizeof(uint32_t), NULL);
    Tutorial_Require(Interrupt_Queue != NULL, 1501U);
    Tutorial_Require(osThreadNew(Interrupt_Task, NULL, &attr) != NULL, 1502U);
}
