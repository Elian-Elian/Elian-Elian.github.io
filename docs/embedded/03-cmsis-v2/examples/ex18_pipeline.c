/** @file ex18_pipeline.c @brief 软件样本→队列→处理→互斥快照；含掉线演示。 */
#include "tutorial.h"

typedef struct { uint32_t sequence; uint32_t value; uint32_t tick; } Struct_Sample;
typedef struct { uint32_t sequence; uint32_t doubled; uint32_t valid; } Struct_Result;

volatile uint32_t g_tutorial_error;
volatile uint32_t g_pause_sampling, g_sample_count, g_sample_drop, g_sample_overrun;
volatile uint32_t g_process_count, g_data_timeout, g_pipeline_error;
/* g_display_*由显示任务单独写；调试器分次读取可能跨越两次更新。 */
volatile uint32_t g_display_sequence, g_display_value, g_display_valid;
static Struct_Result Result;
static osMessageQueueId_t Sample_Queue;
static osMutexId_t Result_Mutex;

static void Sample_Task(void *argument)
{
    (void)argument;
    Struct_Sample sample = {0U, 0U, 0U};
    const uint32_t period = Tutorial_MsToTicks(20U);
    uint32_t next = osKernelGetTickCount();
    for (;;)
    {
        if (g_pause_sampling == 0U)
        {
            sample.value = sample.sequence % 100U; /* 软件测试样本，不是传感器实测。 */
            sample.tick = osKernelGetTickCount();
            osStatus_t status = osMessageQueuePut(Sample_Queue, &sample, 0U, 0U);
            if (status == osOK) ++g_sample_count;
            else if (status == osErrorResource) ++g_sample_drop;
            else ++g_pipeline_error;
            ++sample.sequence;
        }
        next += period;
        uint32_t now = osKernelGetTickCount();
        uint32_t remaining = next - now;
        if ((remaining == 0U) || (remaining > INT32_MAX))
        {
            ++g_sample_overrun;
            next = now + period;
        }
        if (osDelayUntil(next) != osOK)
        {
            ++g_sample_overrun;
            (void)osDelay(1U);
            next = osKernelGetTickCount();
        }
    }
}

static void Process_Task(void *argument)
{
    (void)argument;
    Struct_Sample sample;
    for (;;)
    {
        osStatus_t status = osMessageQueueGet(Sample_Queue, &sample, NULL, Tutorial_MsToTicks(200U));
        if (status == osErrorTimeout) ++g_data_timeout;
        else if (status != osOK) ++g_pipeline_error;
        if (osMutexAcquire(Result_Mutex, Tutorial_MsToTicks(10U)) == osOK)
        {
            if (status == osOK)
            {
                /* 队列中滞留太久的样本也不作为有效数据。 */
                Result.valid = ((uint32_t)(osKernelGetTickCount() - sample.tick) <= Tutorial_MsToTicks(200U));
                Result.sequence = sample.sequence;
                Result.doubled = Result.valid ? sample.value * 2U : 0U;
                ++g_process_count;
            }
            else
            {
                Result.valid = 0U;
                Result.doubled = 0U;
            }
            if (osMutexRelease(Result_Mutex) != osOK) ++g_pipeline_error;
        }
        else ++g_pipeline_error;
    }
}

static void Display_Task(void *argument)
{
    (void)argument;
    for (;;)
    {
        Struct_Result snapshot;
        if (osMutexAcquire(Result_Mutex, Tutorial_MsToTicks(10U)) == osOK)
        {
            snapshot = Result;
            if (osMutexRelease(Result_Mutex) != osOK) ++g_pipeline_error;
            /* 真实串口发送应放在解锁后；本例只更新调试观察变量。 */
            g_display_sequence = snapshot.sequence;
            g_display_value = snapshot.doubled;
            g_display_valid = snapshot.valid;
        }
        else ++g_pipeline_error;
        (void)osDelay(Tutorial_MsToTicks(100U));
    }
}

void Tutorial_Init(void)
{
    const osMutexAttr_t mutex = {.name = "Result", .attr_bits = osMutexPrioInherit};
    const osThreadAttr_t sample = {.name = "Sample", .stack_size = 1024U, .priority = osPriorityAboveNormal};
    const osThreadAttr_t worker = {.name = "Process", .stack_size = 1024U, .priority = osPriorityNormal};
    const osThreadAttr_t display = {.name = "Display", .stack_size = 1024U, .priority = osPriorityBelowNormal};
    Sample_Queue = osMessageQueueNew(8U, sizeof(Struct_Sample), NULL);
    Result_Mutex = osMutexNew(&mutex);
    Tutorial_Require(Sample_Queue != NULL, 1801U);
    Tutorial_Require(Result_Mutex != NULL, 1802U);
    Tutorial_Require(osThreadNew(Sample_Task, NULL, &sample) != NULL, 1803U);
    Tutorial_Require(osThreadNew(Process_Task, NULL, &worker) != NULL, 1804U);
    Tutorial_Require(osThreadNew(Display_Task, NULL, &display) != NULL, 1805U);
}
