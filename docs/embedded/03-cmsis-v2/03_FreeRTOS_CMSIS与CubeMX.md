# 03 FreeRTOS、CMSIS与CubeMX

## 学习目标与问题场景

解释为什么CubeMX选择了CMSIS_V2，工程里仍出现FreeRTOS源码；知道从哪个文件查接口、从哪个文件查实现。

## 原理：三层责任

```mermaid
flowchart TD
    A[应用任务与实验代码] --> B[cmsis_os2.h：统一API声明]
    B --> C[cmsis_os2.c：FreeRTOS适配]
    C --> D[FreeRTOS任务、队列、定时器内核]
    D --> E[Cortex-M移植层：上下文切换和中断]
```

**FreeRTOS内核**决定任务如何切换、如何等待队列、如何管理任务栈等。**CMSIS-RTOS V2**规定面向应用的一套函数、类型、属性和状态码。**STM32CubeMX**依据.ioc生成外设初始化、RTOS配置和构建入口，它不是运行时调度器。

选择CMSIS_V2后，调用`osThreadNew()`通常经适配层进入底层任务创建；你的业务代码看见统一接口，而内核仍然是FreeRTOS。这有助于统一应用写法，但不能保证所有后端支持完全相同的扩展行为。

百问网第6章采用CMSIS_V2创建工程，后续又用原生API讲内核能力。本教程保留其由浅入深的思路，应用示例使用`os...`接口；只在配置、静态控制块和实现限制处解释后端细节。

## 配置步骤

按第04章生成工程，在工程中依次找到：

| 文件或目录 | 主要查什么 |
|---|---|
| `.ioc` | 当前CubeMX配置的事实来源 |
| `cmsis_os2.h` | 函数声明、枚举、属性结构体 |
| `cmsis_os2.c` | 本后端如何实现、哪些参数有限制 |
| `freertos_os2.h` | 适配层依赖哪些配置宏 |
| `FreeRTOSConfig.h` | tick、优先级数量、堆、可选功能 |
| `tasks.c`、`queue.c`、`timers.c` | 内核实现，进阶时再阅读 |
| 根`CMakeLists.txt` | 自己添加教学源码的位置 |

不同CubeMX版本可能生成`freertos.c`或其他RTOS初始化文件。不要只根据文件名操作，应找到实际调用`osThreadNew()`和`osKernelStart()`的位置。

## 完整实验：沿一次调用追踪

使用[ex06_tasks.c](examples/ex06_tasks.c)，在`Tutorial_Init()`、`osThreadNew()`和`Worker_Task()`设置断点。

1. 停在初始化，检查传入的`osThreadAttr_t`。
2. 进入适配层，查看`stack_size`怎样除以`sizeof(StackType_t)`转换成底层栈深度。
3. 继续运行到任务入口，检查参数指针是否指向对应的static参数结构体。
4. 记录“创建任务”和“运行入口”发生的阶段。

## 执行过程与预期现象

启动调度前，两个任务已登记，但入口尚未开始执行。调度启动后才进入任务函数。属性中的`stack_size = 1024`表示1024字节，而非1024个word。

本版本源码明确存在这些限制，后文会逐项用到：

- 不支持`osThreadJoinable`；不要照搬其他后端的join示例。
- 消息队列的`msg_prio`被忽略，不能靠它实现消息优先级排序。
- 不支持robust互斥锁；请求`osMutexRobust`会创建失败。
- 线程标志使用低31位，事件标志在本后端使用低24位。

## 常见错误

- **把CMSIS_V1当作原生FreeRTOS**：V1同样是封装接口，只是另一版接口。
- **复制最新版ARM文档的所有函数**：本机头文件可能没有该接口，先以实际版本为准。
- **随意降低configMAX_PRIORITIES**：本适配层要求56，且要求关闭端口优化任务选择，详见freertos_os2.h。
- **随意混用原生任务通知和线程标志**：它们可能共享底层通知状态，破坏彼此语义。

## 练习与参考答案

1. `osThreadNew()`属于哪一层？答：应用看到的是CMSIS接口，其FreeRTOS实现位于适配层。
2. `.ioc`和`FreeRTOSConfig.h`不一致先改哪个？答：优先核对CubeMX配置及生成流程，避免手改下次被覆盖。
3. 统一接口是否意味着没有后端差异？答：不是，应检查支持范围、配置依赖和实际实现。

资料：[ARM接口总览](https://arm-software.github.io/CMSIS_6/latest/RTOS2/index.html)、[百问网创建工程](https://rtos.100ask.net/zh/FreeRTOS/DShanMCU-F103/chapter6.html)。
