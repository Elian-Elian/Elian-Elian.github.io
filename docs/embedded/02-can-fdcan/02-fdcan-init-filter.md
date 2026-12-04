# 02 · FDCAN 初始化、消息 RAM 与过滤器

---

## 01 FDCAN 初始化与消息 RAM

### 学习目标与问题场景

解释为什么MX_FDCAN1_Init完成后还需要过滤器和Start，以及为什么只改数据数组不能把8字节工程变成64字节CAN FD。

### 函数1：MX_FDCAN1_Init

```c
MX_FDCAN1_Init();
```

**参数：**无显式参数，使用生成文件中的全局句柄hfdcan1。

**作用：**CubeMX生成的项目函数。为句柄填写Instance和Init，再调用HAL_FDCAN_Init；它不是跨工程固定不变的HAL API。

### 函数2：HAL_FDCAN_Init

```c
HAL_FDCAN_Init(hfdcan);
```

**参数：**`hfdcan`：FDCAN_HandleTypeDef指针，包含实例、Init配置、状态和错误字段。

**作用：**应用控制器和消息RAM配置。返回HAL_OK表示本次初始化完成，不能据此判断总线已经收发。

### Init字段：格式和工作模式

| 字段 | 参数作用 | 当前工程 |
|---|---|---|
| FrameFormat | 控制器采用经典CAN、FD不变速或FD变速模式 | FDCAN_FRAME_CLASSIC |
| Mode | 正常、内部回环、外部回环、监听等工作方式 | FDCAN_MODE_NORMAL |
| AutoRetransmission | 仲裁后传输失败时是否按控制器规则自动重发 | ENABLE |
| TransmitPause | 配置发送暂停行为 | DISABLE |
| ProtocolException | 配置协议异常处理 | DISABLE |

正常模式下通常需要另一个能应答的正常节点。内部回环适合检查软件路径，但不能证明外部收发器或接线可用。

### Init字段：位时序

| 字段 | 单位和含义 |
|---|---|
| NominalPrescaler | 标称时间量子分频值 |
| NominalTimeSeg1 / NominalTimeSeg2 | 标称位段时间量子数 |
| NominalSyncJumpWidth | 标称重同步最大调整量，单位为时间量子 |
| DataPrescaler | CAN FD变速数据阶段的分频值 |
| DataTimeSeg1 / DataTimeSeg2 | FD数据阶段位段量子数 |
| DataSyncJumpWidth | FD数据阶段重同步最大调整量 |

不是只要Data字段存在就正在使用CAN FD。当前经典CAN模式的数据不会因为这些字段被填写就以FD高速数据段发送。

### Init字段：消息RAM和资源数量

| 字段 | 作用 |
|---|---|
| MessageRAMOffset | 本实例消息RAM起始偏移，本地H7 HAL以32位字为单位 |
| StdFiltersNbr / ExtFiltersNbr | 标准和扩展过滤器数量 |
| RxFifo0ElmtsNbr / RxFifo1ElmtsNbr | FIFO0、FIFO1可存储的元素数量 |
| RxFifo0ElmtSize / RxFifo1ElmtSize | 每个接收元素的数据区容量 |
| RxBuffersNbr / RxBufferSize | 专用接收缓冲区数量和容量 |
| TxEventsNbr | 发送事件FIFO元素数量 |
| TxBuffersNbr | 专用发送缓冲区数量 |
| TxFifoQueueElmtsNbr | 发送FIFO/队列使用的元素数量 |
| TxFifoQueueMode | 按FIFO或队列规则选择待发元素 |
| TxElmtSize | 每个发送元素的数据区容量 |

FIFO是硬件报文存储区，并非RTOS队列。元素容量是可装载的最大数据区，实际一帧长度还由DLC确定。多个FDCAN实例的消息RAM区必须不重叠、总量不超限；偏移应根据资源布局计算，不要照搬别的项目。

### 当前工程实际配置

| 项目 | FDCAN1 | FDCAN2 | FDCAN3 |
|---|---|---|---|
| 模式 | 经典CAN正常模式 | 经典CAN正常模式 | 经典CAN正常模式 |
| NominalPrescaler | 3 | 3 | 6 |
| 标准/扩展过滤器数 | 1 / 0 | 1 / 0 | 1 / 1 |
| FIFO0元素数 | 16 | 16 | 16 |
| 发送FIFO元素数 | 8 | 8 | 8 |
| 接收/发送元素容量 | 8字节 | 8字节 | 8字节 |
| 消息RAM偏移 | 0 | 853 | 1706 |

这些数字来自当前fdcan.c。只看到分频3和6还不能直接报出位速率，必须结合实际FDCAN内核时钟及位段计算。

### 函数3：HAL_FDCAN_Start

`HAL_FDCAN_Start(hfdcan)`：参数选择实例，作用是启动控制器。通常在配置过滤器、全局策略和通知后调用；返回HAL状态。

### 函数4：HAL_FDCAN_Stop

`HAL_FDCAN_Stop(hfdcan)`：参数选择实例，作用是停止控制器，以便重配或按恢复流程处理。停止CAN外设不能替代电机失能与通信超时保护。

### 配置步骤与简单示例

先在CubeMX核对.ioc、生成的fdcan.c、main.h和中断配置，再在用户区或已有驱动中接入过滤器和启动。下面只演示阶段顺序，函数体在完整实验中给出：

```text
MX_FDCAN1_Init
  → HAL_FDCAN_ConfigFilter
  → HAL_FDCAN_ConfigGlobalFilter
  → HAL_FDCAN_ActivateNotification（需要中断时）
  → HAL_FDCAN_Start
```

### 常见错误与练习

- Init完成就以为可以直接收发，忽略Start或中断配置。
- 多实例消息RAM范围重叠，或过滤器数量为0却配置FilterIndex=0。
- 把8字节数组换成64字节后，仍保留8字节消息RAM元素。

**问题：**FIFO有16个元素，每个容量8字节，是否能把一帧当成128字节？

**答案：**不能。这表示可保存16帧，每帧有效长度仍受帧格式、DLC和元素容量约束。

---

## 02 FDCAN 过滤器与中断通知

### 学习目标与问题场景

知道“总线有报文、分析仪也看得到，但程序收不到”时，过滤器、FIFO和通知分别应检查什么。

### 函数1：HAL_FDCAN_ConfigFilter

```c
HAL_FDCAN_ConfigFilter(hfdcan, sFilterConfig);
```

**参数：**`hfdcan`：实例句柄；`sFilterConfig`：输入的FDCAN_FilterTypeDef地址。

**作用：**写入一条标准或扩展过滤规则，返回HAL状态。配置数量必须在Init预留资源内。

| 配置字段 | 含义 |
|---|---|
| IdType | FDCAN_STANDARD_ID或FDCAN_EXTENDED_ID |
| FilterIndex | 对应类型的过滤器索引，通常从0开始 |
| FilterType | FDCAN_FILTER_MASK掩码、RANGE范围或DUAL双ID等 |
| FilterConfig | 匹配后送FIFO0、FIFO1、专用缓冲区或拒绝 |
| FilterID1 | 掩码模式为参考ID；范围模式为下限；双ID模式为第一个ID |
| FilterID2 | 掩码模式为掩码；范围模式为上限；双ID模式为第二个ID |
| RxBufferIndex | 仅送专用接收缓冲区时用于选择缓冲区 |

掩码规则是 `(received_id & mask) == (reference_id & mask)`。掩码1表示该位需要一致；掩码0表示不关心。不要把同一字段在不同FilterType中的含义混用。

### 函数2：HAL_FDCAN_ConfigGlobalFilter

```c
HAL_FDCAN_ConfigGlobalFilter(hfdcan, NonMatchingStd, NonMatchingExt,
                            RejectRemoteStd, RejectRemoteExt);
```

| 参数 | 作用 |
|---|---|
| hfdcan | 指定实例 |
| NonMatchingStd | 没匹配标准规则的标准帧，拒绝或接收至某FIFO |
| NonMatchingExt | 没匹配扩展规则的扩展帧，拒绝或接收至某FIFO |
| RejectRemoteStd | 标准远程帧直接拒绝，或继续按过滤器处理 |
| RejectRemoteExt | 扩展远程帧直接拒绝，或继续按过滤器处理 |

`FDCAN_FILTER_REMOTE` 表示继续过滤，`FDCAN_REJECT_REMOTE` 才是直接拒绝。不能只配置精确ID过滤器，却忘了全局策略仍可能接收其他报文。

### 函数3：HAL_FDCAN_ActivateNotification

```c
HAL_FDCAN_ActivateNotification(hfdcan, ActiveITs, BufferIndexes);
```

| 参数 | 作用 |
|---|---|
| hfdcan | 指定实例 |
| ActiveITs | 启用的事件位，可用按位或组合 |
| BufferIndexes | 部分发送缓冲区通知所用索引掩码；只开FIFO新报文事件时传0 |

常见事件为FIFO0_NEW_MESSAGE、BUS_OFF、ERROR_PASSIVE、ARB_PROTOCOL_ERROR、DATA_PROTOCOL_ERROR。开启通知并不自动替你补齐NVIC和IRQ入口。

### 函数4：HAL_FDCAN_IRQHandler

`HAL_FDCAN_IRQHandler(hfdcan)`：由芯片中断入口调用，读取并处理已启用事件，调用对应HAL回调。通常应沿用CubeMX生成的IRQ入口。

### 简单示例：只收一个标准ID

本例供独立工程使用。Init须至少分配1个标准过滤器和FIFO0资源；`id`由调用者提供。本例会覆盖过滤器0和全局策略，不能直接插入正在管理多个设备的现有总线。

```cpp
#include "fdcan.h"

HAL_StatusTypeDef Demo_Config_Filter(FDCAN_HandleTypeDef *hfdcan, uint16_t id)
{
    if (id > 0x7FFU) { return HAL_ERROR; }
    FDCAN_FilterTypeDef filter = {};
    filter.IdType = FDCAN_STANDARD_ID;
    filter.FilterIndex = 0;
    filter.FilterType = FDCAN_FILTER_MASK;
    filter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    filter.FilterID1 = id;
    filter.FilterID2 = 0x7FFU;
    HAL_StatusTypeDef status = HAL_FDCAN_ConfigFilter(hfdcan, &filter);
    if (status != HAL_OK) { return status; }
    return HAL_FDCAN_ConfigGlobalFilter(hfdcan, FDCAN_REJECT, FDCAN_REJECT,
                                        FDCAN_REJECT_REMOTE, FDCAN_REJECT_REMOTE);
}
```

### 执行过程与预期现象

帧先通过过滤规则，匹配id的标准数据帧进入FIFO0。上例只限制ID及远程帧策略，业务仍需检查DLC和FDFormat。启用接收通知后还要正确实现取帧回调；使用轮询则不必为了取帧而开启新报文通知。

### 常见错误与练习

- 标准帧规则配置到扩展过滤器资源中。
- 掩码0误认为全拒绝，实际上它不限制任何ID位。
- 把FIFO满后的报文自动转给FIFO1当成默认行为。

**问题：**只收0x200～0x20F，可用什么掩码思路？

**答案：**参考ID为0x200、标准ID掩码为0x7F0，低4位不比较；还应明确全局策略和帧类型检查。
