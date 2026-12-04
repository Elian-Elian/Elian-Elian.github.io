# 嵌入式软件学习路线

欢迎来到 **ElianNotes · 嵌入式软件** 板块。本板块面向 STM32（尤其是 STM32H723 / Robocon 机器人电控开发）构建了一套精炼、无冗余的系统笔记。

## 推荐学习路径

按照“驱动外设 → 总线通信 → 多任务框架 → 闭环控制 → 整车实战”的顺序推进：

| 阶段 | 模块 | 核心内容 | 入口 |
| :---: | :--- | :--- | :--- |
| **01** | **STM32 HAL 外设基础**（速查 + 9 篇） | 一页函数速查、信号与帧基础、UART/DMA、I2C、SPI、RS485、GPIO、TIM/PWM、ADC、时基解析 | [HAL 一页速查手册](01-hal/cheatsheet.md) |
| **02** | **CAN 与 FDCAN 专题**（速查 + 5 篇） | 一页函数速查、bxCAN 基础、FDCAN 初始化与消息 RAM、过滤器、FIFO 中断、错误恢复 | [CAN / FDCAN 速查](02-can-fdcan/cheatsheet.md) |
| **03** | **FreeRTOS / CMSIS-V2**（速查 + 18 讲） | 一页 RTOS2 函数速查、任务调度、内存栈、队列、信号量、互斥锁、事件标志与实战 | [CMSIS-RTOS2 速查](03-cmsis-v2/cheatsheet.md) |
| **04** | **PID 控制算法**（速查 + 4 篇） | 公式与调参口诀速查、离散闭环原理、通用 C/C++ PID 实现与多环串级调参 | [PID 公式与调参速查](04-pid/cheatsheet.md) |
| **05** | **实战与开源参考** | 华南理工 R1/R2、达妙 MC02 等参考工程拆解，以及自己的 Robocon 实战复盘 | [开源参考索引](../references/open-source.md) |

## 如何自己修改这些笔记？

- 每篇正文右上角都显示了它对应的本地文件路径（例如 `docs/embedded/01-hal/01-uart.md`），点击 **复制路径** 即可快速定位。
- 用 **VS Code / Typora / Obsidian** 直接打开该 `.md` 文件修改并保存，浏览器刷新就能立刻看到最新内容。
- 按 `Ctrl + K` 可全站检索所有笔记标题与正文。
