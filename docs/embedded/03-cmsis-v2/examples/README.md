# 分章实验使用说明

[教程目录](../README.md) · [接入步骤](../04_创建H723教学工程.md)

这些源码是供独立CubeMX教学工程选择使用的实验，每次只加入**一份ex文件**和公共头`tutorial.h`。它们各自定义`Tutorial_Init()`及自己的观察变量，不能同时加入同一个固件目标。

| 源码 | 目的 | 调试观察入口 | 手工边界操作 |
|---|---|---|---|
| [ex06_tasks.c](ex06_tasks.c) | 两任务、参数、句柄 | g_fast_count、g_slow_count | 改周期；降低教学堆预算复现创建失败 |
| [ex07_schedule.c](ex07_schedule.c) | 优先级与饥饿 | g_high_count、g_low_count | g_starve_low设1再恢复0 |
| [ex08_periodic.c](ex08_periodic.c) | 绝对周期与超期 | g_cycle_count、g_overrun_count | g_extra_work_ms设30 |
| [ex09_static.c](ex09_static.c) | 静态任务与栈余量 | g_static_count、g_stack_free_bytes | 核对map和对齐，覆盖最坏调用路径 |
| [ex09_pool.c](ex09_pool.c) | 固定块池容量 | g_pool_full_count、g_pool_cycle_count | 改池容量并相应调整申请次数 |
| [ex10_queue.c](ex10_queue.c) | 按值消息与队列满 | g_sent_count、g_queue_full_count | g_consumer_delay_ms设0或300 |
| [ex11_semaphore.c](ex11_semaphore.c) | 通知与超时 | g_acquire_count、g_timeout_count | g_pause_producer设1再恢复0 |
| [ex12_mutex.c](ex12_mutex.c) | 保护共享字段 | g_pair_value、g_mutex_mismatch | 在教学副本放大未持锁交错窗口 |
| [ex13_flags.c](ex13_flags.c) | 线程通知与组合条件 | g_thread_wake_count、g_event_wake_count | g_skip_b设1再恢复0 |
| [ex14_timer.c](ex14_timer.c) | 周期与单次定时器 | g_periodic_callback_count、g_once_callback_count | 在任务上下文演示Stop/Restart |
| [ex15_isr.c](ex15_isr.c) | 合法ISR→任务队列 | g_irq_ready、g_irq_consumed | 需确认中断接入后才有事件 |
| [ex18_pipeline.c](ex18_pipeline.c) | 完整消息和超时链 | g_display_valid、g_display_value | g_pause_sampling设1再恢复0 |

01～05章复用第06/07章程序观察基础概念；16章用静态任务程序观察内存位置，17章复用已有程序定位故障，不为概念章节另造重复程序。

## 接入约定

1. 应用示例按C11编译。第09章静态任务文件额外依赖FreeRTOS控制块类型，其余应用代码不直接调用原生API。
2. 在根CMake目标中加入当前ex文件，包含本目录。完整示例见第04章。
3. 在内核已初始化、调度未启动的用户区域调用一次`Tutorial_Init()`。保留原有生成的osKernelInitialize/osKernelStart，不重复调用。
4. 保留一个会阻塞的默认任务；检查所选章需要的OS2与FreeRTOS配置。
5. 创建失败通过`g_tutorial_error`定位：错误码前缀与章节有关，具体数字直接对应Require所在行。
6. `Tutorial_Require()`仅用于调度启动前失败停住。它不负责硬件安全停机，也不应被复制成任务内的通用错误处理。

所有示例中的数值是人工测试数据。没有驱动真实电机，没有预设按键有效电平，没有串口重定向和DMA接线假设。

## 观察变量与并发边界

volatile使调试观察更直接，但不提供互斥或原子读改写。实验业务对象通过队列、信号量、标志或mutex交接；共享诊断错误计数可能由多个执行流更新，只作为辅助观察，不当成精确并发统计。若业务要求精确累计，应按目标平台采用单写者、原子操作或明确同步。Watch分次读取多个字段也不是一致快照。

调试输入变量由调试器修改，属于实验控制；不要把它们等同于已经完成校验和超时保护的遥控指令。

## 编译检查

在安装有配套工具的Windows PowerShell中执行：

```powershell
& '.\docs\CMSIS_V2教程\examples\verify.ps1'
```

脚本默认寻找用户STM32Cube Repository中的V1.13.0包和STM32扩展安装的ARM GCC，主机边界测试使用PATH里的gcc。可显式指定：

```powershell
& '.\docs\CMSIS_V2教程\examples\verify.ps1' `
    -CubeRoot 'C:\Users\jiang\STM32Cube\Repository\STM32Cube_FW_H7_V1.13.0' `
    -ArmCompiler 'C:\Users\jiang\AppData\Local\stm32cube\bundles\gnu-tools-for-stm32\14.3.1+st.2\bin\arm-none-eabi-gcc.exe' `
    -HostCompiler 'C:\clionToolchains\mingw64\bin\gcc.exe'
```

检查使用实际cmsis_os2.h、FreeRTOS头文件、Cortex-M7端口和包内NUCLEO-H723ZG例程的配置；这个NUCLEO配置仅用于类型编译检查，不是向你的板卡移植硬件配置。输出保存在工程`build/tutorial_validation`，不改当前固件目标。

检查范围：独立C文件编译、换算边界和教程本地链接。**没有链接成教学固件，没有模拟FreeRTOS调度器，没有烧录开发板。** `Tutorial_Init()`的实际接入、完整工程链接、中断硬件与时序都要在你的教学工程继续验证。
