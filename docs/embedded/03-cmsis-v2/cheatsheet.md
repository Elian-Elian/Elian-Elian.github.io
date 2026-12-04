# CMSIS-RTOS2 / FreeRTOS 常用函数一页速查

本页汇总 STM32CubeMX 默认生成的 **CMSIS-RTOS V2** 标准接口（底层通常为 FreeRTOS），按「任务 → 延时 → 队列 → 信号量 → 互斥锁 → 事件标志 → 定时器」分类速查，适用于 F4 / G4 / H7 等全系列 STM32。

---

## 1. 线程（任务）管理

```c
// 定义任务属性与句柄
osThreadId_t myTaskHandle;
const osThreadAttr_t myTask_attributes = {
    .name       = "myTask",
    .stack_size = 256 * 4,             // 单位：字节（注意不是字！）
    .priority   = (osPriority_t)osPriorityNormal,
};

// 创建任务
myTaskHandle = osThreadNew(StartMyTask, NULL, &myTask_attributes);

// 常用控制
osThreadYield();                       // 主动让出 CPU 给同优先级就绪任务
osThreadTerminate(myTaskHandle);       // 终止指定任务
osThreadExit();                        // 终止当前任务自身
uint32_t freeStack = osThreadGetStackSpace(myTaskHandle); // 查询剩余栈空间（排查爆栈神器）
```

---

## 2. 延时与固定周期任务

```c
// 相对延时（从调用时刻起挂起 N 个 tick；默认 1 tick = 1ms）
osDelay(10);

// 绝对周期延时（推荐用于控制环路，避免计算耗时造成周期漂移）
uint32_t tick = osKernelGetTickCount();
for (;;) {
    // 执行控制逻辑...
    tick += 5;                         // 严格 5ms 周期
    osDelayUntil(tick);
}
```

---

## 3. 消息队列（任务间 / 中断向任务传数据）

```c
// 创建队列（最多存 16 条，每条大小为 sizeof(MyMsg_t)）
osMessageQueueId_t msgQueue = osMessageQueueNew(16, sizeof(MyMsg_t), NULL);

// 发送消息（在中断 ISR 中调用时，timeout 必须填 0！）
osMessageQueuePut(msgQueue, &txMsg, 0, 0);

// 接收消息（osWaitForever 表示永久阻塞等待）
if (osMessageQueueGet(msgQueue, &rxMsg, NULL, osWaitForever) == osOK) {
    // 处理 rxMsg
}
```

---

## 4. 信号量（同步与资源计数）

```c
// 二值信号量（最大计数 1，初始计数 0，常用于中断通知任务）
osSemaphoreId_t rxSem = osSemaphoreNew(1, 0, NULL);

// 释放信号量（可在中断 ISR 中调用）
osSemaphoreRelease(rxSem);

// 获取信号量（任务中阻塞等待）
if (osSemaphoreAcquire(rxSem, osWaitForever) == osOK) {
    // 收到事件通知，开始处理
}
```

---

## 5. 互斥锁（保护共享外设 / 共享结构体）

> 注意：**互斥锁支持优先级继承，严禁在中断（ISR）中调用！**

```c
osMutexId_t busMutex = osMutexNew(NULL);

if (osMutexAcquire(busMutex, 100) == osOK) {
    // 访问共享资源（如共用 SPI / I2C 总线或共享全局结构体）
    osMutexRelease(busMutex);
}
```

---

## 6. 事件标志组（多条件触发）

```c
osEventFlagsId_t evtFlags = osEventFlagsNew(NULL);

// 置位指定 bit（可在中断 ISR 中调用）
osEventFlagsSet(evtFlags, 0x01U);

// 等待指定 bit（osFlagsWaitAny 任一满足 / osFlagsWaitAll 全部满足）
uint32_t flags = osEventFlagsWait(evtFlags, 0x01U | 0x02U, osFlagsWaitAny, osWaitForever);
```

---

## 7. 软件定时器

```c
osTimerId_t heartTimer = osTimerNew(HeartbeatCallback, osTimerPeriodic, NULL, NULL);
osTimerStart(heartTimer, 500);         // 每 500 tick 触发一次
osTimerStop(heartTimer);
```

---

## 8. 中断（ISR）中能不能调用？速查表

| 接口 | 可在 ISR 调用？ | 关键限制 |
| :--- | :---: | :--- |
| `osMessageQueuePut` / `Get` | ✅ | `timeout` 必须为 **`0`** |
| `osSemaphoreRelease` / `Acquire` | ✅ | `Acquire` 时 `timeout` 必须为 **`0`** |
| `osEventFlagsSet` | ✅ | 仅用于通知，不可在 ISR 中 `Wait` |
| `osThreadFlagsSet` | ✅ | 仅用于通知 |
| `osMutexAcquire` / `Release` | ❌ | 严禁在 ISR 中使用 |
| `osDelay` / `osDelayUntil` | ❌ | 严禁在 ISR 中阻塞 |
| `HAL_Delay` | ❌ | RTOS 下不要在任务或中断里乱用 |
