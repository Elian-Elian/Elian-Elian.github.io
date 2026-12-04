# 附录：API速查与原教程对照

## A. 最小使用顺序

```text
HAL与外设初始化
  → osKernelInitialize
  → 创建消息/同步对象和任务（Tutorial_Init）
  → osKernelStart
  → 任务按事件或周期执行
```

返回句柄的New接口先检查NULL；返回osStatus_t的接口检查osOK；返回标志位的接口先检查osFlagsError；内存池申请失败返回NULL。不能用同一个“非零就是成功”规则处理全部CMSIS接口。

## B. 常用接口速查

| 功能 | CMSIS_V2接口 | 关键参数/结果 | 章节 |
|---|---|---|---|
| 内核启动 | osKernelInitialize、osKernelStart | 正确生命周期中各调用一次 | 05 |
| 内核状态 | osKernelGetState | Ready与Running含义不同 | 05 |
| 当前tick/频率 | osKernelGetTickCount、osKernelGetTickFreq | 计数单位tick，频率Hz | 08 |
| 创建任务 | osThreadNew | 属性stack_size按字节，返回句柄 | 06 |
| 当前任务 | osThreadGetId | 不用NULL猜测“自己” | 09 |
| 任务状态 | osThreadGetState | CMSIS状态映射不等同原生枚举 | 07 |
| 任务优先级 | osThreadSetPriority、osThreadGetPriority | 使用osPriority_t | 07 |
| 同级让出 | osThreadYield | 不保证低优先级任务运行 | 07 |
| 自行退出 | osThreadExit | 退出前释放资源，不依赖入口return | 06 |
| 终止其他任务 | osThreadTerminate | 需有效句柄与资源退出协议 | 07 |
| 暂停/恢复 | osThreadSuspend、osThreadResume | 不是事件传递的通用替代 | 07 |
| 历史栈余量 | osThreadGetStackSpace | 本后端转换为字节 | 09 |
| 相对/绝对等待 | osDelay、osDelayUntil | 后者传绝对目标tick | 08 |
| 创建队列 | osMessageQueueNew | 容量项数、每项字节数 | 10 |
| 队列读写 | osMessageQueuePut、osMessageQueueGet | 成功复制数据；msg_prio本地忽略 | 10 |
| 队列查询 | osMessageQueueGetCount/GetSpace | 只是瞬时状态，不是操作成功保证 | 10 |
| 队列复位/删除 | osMessageQueueReset/Delete | 在应用协议允许时操作，不与正在使用者竞态 | 10 |
| 信号量 | osSemaphoreNew/Acquire/Release | max_count与initial_count | 11 |
| 互斥锁 | osMutexNew/Acquire/Release | 所有者、短临界区、失败不访问资源 | 12 |
| 线程标志 | osThreadFlagsSet/Wait | 低31位，等待当前线程自身标志 | 13 |
| 事件标志 | osEventFlagsNew/Set/Wait | 本地低24位，Any/All和清除规则 | 13 |
| 软件定时器 | osTimerNew/Start/Stop | Start单位tick，短回调 | 14 |
| 内存池 | osMemoryPoolNew/Alloc/Free | 固定块，申请者负责归还 | 09 |

查询、Reset、Delete和暂停接口在这里作为进阶索引列出，不代表可以在任意上下文使用。删除对象前应确保没有仍在引用该对象的任务、ISR或异步操作；不要拿删除后句柄继续查询。

## C. 与FreeRTOS原生API对照

这是“解决相近问题”的映射，不是字符串替换表。

| 原生API或能力 | CMSIS_V2方式 | 不能直接照搬之处 |
|---|---|---|
| xTaskCreate | osThreadNew | 栈word→字节，优先级枚举与属性，返回句柄方式 |
| xTaskCreateStatic | osThreadNew配静态属性 | 控制块与栈都要提供，类型仍依赖后端 |
| vTaskDelay | osDelay | 都使用tick；不依赖osDelay(0)让出CPU |
| xTaskDelayUntil/vTaskDelayUntil | osDelayUntil | 原生维护上次唤醒变量，CMSIS直接传绝对目标 |
| vTaskDelete(NULL) | osThreadExit | osThreadTerminate(NULL)不是本教程支持的自删写法 |
| vTaskDelete(handle) | osThreadTerminate(handle) | 退出时的资源与生命周期需另行设计 |
| vTaskSuspend/vTaskResume | osThreadSuspend/Resume | 状态查询不完全相同 |
| vTaskPrioritySet | osThreadSetPriority | 不能照搬原生数值与configMAX_PRIORITIES范围 |
| xQueueCreate/Send/Receive | osMessageQueueNew/Put/Get | 参数顺序、返回码、数据大小、消息优先级实现限制 |
| xQueueOverwrite | 没有可直接照搬的通用CMSIS覆盖接口 | 明确最新值语义与并发策略，再选择实现 |
| Queue Set | 没有完整的一对一CMSIS接口 | 根据业务用带类型的合并队列或事件条件设计 |
| 二进制/计数信号量 | osSemaphoreNew | 明确最大值与初始值 |
| mutex/recursive mutex | osMutexNew配属性 | 所有权，递归获取与释放次数 |
| Event Group | osEventFlags | 本地有效位数与ISR延后行为 |
| xTaskNotify中的置位模式 | osThreadFlags | 仅适用于相匹配的位通知语义 |
| 通知计数/通知值覆盖 | 队列或信号量等 | 不等同反复Set线程标志 |
| xTimerCreate/Start | osTimerNew/Start | 回调签名和错误返回不同 |
| pvPortMalloc | 按对象创建或固定块池建模 | CMSIS没有覆盖所有后端通用malloc的等价应用接口 |
| xxxFromISR | 逐个核对的CMSIS统一接口 | 合法ISR上下文、timeout=0、NVIC阈值仍必须满足 |

## D. 配置依赖核对表

本表针对CubeH7 V1.13.0。优先通过CubeMX配置生成，手工调整只放在支持的USER CODE或自定义入口，生成后重新核对。

| 能力 | 关键配置 |
|---|---|
| CMSIS任务优先级 | configMAX_PRIORITIES=56，configUSE_PORT_OPTIMISED_TASK_SELECTION=0 |
| tick宽度 | configUSE_16_BIT_TICKS=0 |
| 基本等待 | INCLUDE_vTaskDelay=1，INCLUDE_xTaskDelayUntil=1 |
| 线程生命周期 | INCLUDE_vTaskDelete=1，INCLUDE_xTaskGetCurrentTaskHandle=1 |
| 内核状态 | INCLUDE_xTaskGetSchedulerState=1 |
| 任务状态/优先级 | INCLUDE_eTaskGetState=1，INCLUDE_uxTaskPriorityGet=1，INCLUDE_vTaskPrioritySet=1 |
| 暂停与永久等待相关实现 | INCLUDE_vTaskSuspend=1；configUSE_OS2_THREAD_SUSPEND_RESUME按需开启 |
| 栈余量 | INCLUDE_uxTaskGetStackHighWaterMark=1 |
| 线程标志 | configUSE_TASK_NOTIFICATIONS=1，configUSE_OS2_THREAD_FLAGS=1 |
| 互斥 | configUSE_MUTEXES=1，configUSE_OS2_MUTEX=1，INCLUDE_xSemaphoreGetMutexHolder=1 |
| 递归互斥 | 另需configUSE_RECURSIVE_MUTEXES=1 |
| 内存池 | configUSE_COUNTING_SEMAPHORES=1，以及所需分配方式支持 |
| 软件定时器 | configUSE_TIMERS=1，configUSE_OS2_TIMER=1，正确服务任务/队列预算 |
| ISR事件标志 | configUSE_OS2_EVENTFLAGS_FROM_ISR=1，INCLUDE_xTimerPendFunctionCall=1，configUSE_TIMERS=1 |
| 线程枚举 | configUSE_TRACE_FACILITY=1，configUSE_OS2_THREAD_ENUMERATE=1 |
| 静态创建 | configSUPPORT_STATIC_ALLOCATION=1，完整静态属性和内核任务内存支持 |

某些Cube生成版本使用`INCLUDE_xQueueGetMutexHolder`别名，FreeRTOS头文件会做兼容；以本地freertos_os2.h检查的宏最终值为准。不要为了通过编译关闭必要的适配功能。

本包还存在“头文件有声明、后端不实现全部能力”的情况，例如joinable线程、robust互斥，以及部分可选查询接口。选择新函数前同时查声明、实现与编译配置，不把本表外的接口视为默认可用。

额外注意：本版`osThreadFlagsWait(..., osFlagsNoClear, ...)`会保留通知位值，但底层等待仍消费通知状态，后续等待不保证仅凭保留位立即返回。它与事件标志的持续条件行为不能混为一谈，详见第13章。`osDelay(0)`在本地返回成功而不执行让出操作，也不应用来代替yield。

## E. 常见结果判读

| 结果 | 常见含义 | 下一步 |
|---|---|---|
| New返回NULL | 参数、支持范围或内存条件不满足 | 检查属性与配置，再查堆 |
| osOK | 本次接口操作被接受/成功 | 不等于外设业务已完成 |
| osErrorResource | 当前资源不满足，例如零等待队列满 | 丢弃统计或按协议重试 |
| osErrorTimeout | 非零有限等待结束仍未满足 | 标记无数据或资源不可用 |
| osErrorParameter | 参数不合法、过期绝对时间等 | 核对单位、范围和句柄 |
| osErrorISR | 当前上下文不允许 | 移到任务或选合法ISR接口 |
| osFlagsErrorTimeout等 | 标志API的无符号错误码 | 先用osFlagsError检测，不能按普通位解释 |

不要混淆`osStatus_t`与标志API的uint32_t错误返回。`osWaitForever`是接口约定的无限等待值，不是普通的“很大毫秒数”。

## F. 百问网章节对应

| 百问网内容 | 本教程学习位置 | 调整 |
|---|---|---|
| 第1章课程与第2章程序设计模式 | 01～03 | 结合H723与裸机过渡 |
| 第3～6章环境、板卡、配置 | 04～05 | 改为H723、CMake，先不依赖配套F103模块 |
| 第7章源码概述 | 03、05及各章实现依据 | 区分统一接口、适配与内核 |
| 第8章内存管理 | 09 | 加静态CMSIS任务、栈字节单位与内存池 |
| 第9章任务管理 | 06～08 | 统一osThread接口，绝对周期与超期策略 |
| 第10章同步通信 | 10～13 | 从数据、计数、互斥、条件选择机制 |
| 第11章队列 | 10 | 明确msg_prio忽略与无通用覆盖接口 |
| 第12章信号量 | 11 | 从max_count/initial_count入手 |
| 第13章互斥 | 12 | 说明继承、死锁、robust限制 |
| 第14章事件组 | 13 | 本后端24位事件标志 |
| 第15章任务通知 | 13及本附录 | 只对照语义相符部分，不机械替换 |
| 第16章软件定时器 | 14 | 统一回调接口，服务任务上下文 |
| 第17章中断管理 | 15 | 无须手写FromISR后缀，仍需合法优先级 |
| 第18～19章资源与调试 | 12、16～18 | 加H723内存与完整数据链排查 |

原教程入口：[百问网](https://rtos.100ask.net/zh/FreeRTOS/DShanMCU-F103/)。本教程没有逐行复刻原代码，原生扩展能力也不假装全部属于CMSIS标准。

## G. 资料与版本核验

- [ARM CMSIS-RTOS2接口目录](https://arm-software.github.io/CMSIS_6/latest/RTOS2/modules.html)：用于查标准接口；页面最新版可能超过本地包版本。
- [ST FreeRTOS中间件仓库](https://github.com/STMicroelectronics/stm32-mw-freertos)：便于查演进；在线master不能代替本机V1.13.0的实际文件。
- [ST H723产品资料入口](https://www.st.com/en/microcontrollers-microprocessors/stm32h723zg.html)：查芯片文档与器件规格。
- 本地包安装路径通常为`C:\Users\jiang\STM32Cube\Repository\STM32Cube_FW_H7_V1.13.0`，换电脑后改成实际路径。
- 核对文件包括`cmsis_os2.h`、`cmsis_os2.c`、`freertos_os2.h`、`task.h`和H723示例`FreeRTOSConfig.h`。版本判断来自本地文件，不把在线最新分支当成本地实现。
