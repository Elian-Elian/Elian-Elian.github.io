# 03 · FDCAN 发送帧头与 FIFO 中断接收

---

## 03 FDCAN 发送帧头与入队

### 学习目标与问题场景

解释“调用发送函数返回HAL_OK，但电机没动作”时有哪些阶段尚未得到确认。发送FIFO只是控制器中的待发存储区。

### 函数1：HAL_FDCAN_AddMessageToTxFifoQ

```c
HAL_FDCAN_AddMessageToTxFifoQ(hfdcan, pTxHeader, pTxData);
```

| 参数 | 方向和作用 |
|---|---|
| hfdcan | 输入：使用哪个FDCAN实例 |
| pTxHeader | 输入：FDCAN_TxHeaderTypeDef结构体地址 |
| pTxData | 输入：待发送载荷地址，必须与声明的数据长度匹配 |

**作用：**将报文写入消息RAM并提交硬件发送请求。HAL_OK表示提交成功，不表示得到对端应用确认。

本地HAL在函数调用期间复制载荷到消息RAM，它不是UART那种函数返回后仍持续读取用户数组的DMA发送。调用期间数组必须有效，不能与其他执行流同时改写；返回后硬件发送使用消息RAM副本。

### 帧头字段逐个解释

| 字段 | 常见值 | 作用 |
|---|---|---|
| Identifier | 协议规定的报文ID | 标准ID不超过0x7FF，扩展ID不超过0x1FFFFFFF |
| IdType | FDCAN_STANDARD_ID / FDCAN_EXTENDED_ID | 指定11位还是29位标识符 |
| TxFrameType | FDCAN_DATA_FRAME | 发送数据帧；不要把帧类型当电机控制模式 |
| DataLength | FDCAN_DLC_BYTES_2等宏 | 指定本帧数据长度编码 |
| ErrorStateIndicator | FDCAN_ESI_ACTIVE等 | FD帧错误状态指示相关字段，不用于清除故障 |
| BitRateSwitch | FDCAN_BRS_OFF / ON | CAN FD数据阶段是否变速；经典CAN用OFF |
| FDFormat | FDCAN_CLASSIC_CAN / FDCAN_FD_CAN | 本帧使用经典CAN还是CAN FD |
| TxEventFifoControl | FDCAN_NO_TX_EVENTS / STORE_TX_EVENTS | 是否保存发送事件，需预留事件FIFO资源 |
| MessageMarker | 0～255 | 发送事件中的用户标记，不是CAN线上额外载荷 |

### 函数2：HAL_FDCAN_GetTxFifoFreeLevel

`HAL_FDCAN_GetTxFifoFreeLevel(hfdcan)`：参数是句柄，返回空闲发送元素数量，0表示当前没有空闲元素。

查询只是瞬时状态。中断或其他代码可能同时发送，最终结果应以AddMessageToTxFifoQ的返回值为准。

### 函数3：HAL_FDCAN_IsTxBufferMessagePending

`HAL_FDCAN_IsTxBufferMessagePending(hfdcan, TxBufferIndex)`：第二个参数按本地HAL要求传发送缓冲区位掩码，查询相应请求是否仍挂起。不能把任意报文ID当作BufferIndex传入。

### 函数4：HAL_FDCAN_AbortTxRequest

`HAL_FDCAN_AbortTxRequest(hfdcan, BufferIndex)`：请求取消相应缓冲区的待发报文，返回HAL状态。已完成发送的报文不能通过取消请求收回；应用也需处理取消过程和设备超时。

### 简单示例：发一个16位数

前提：控制器为经典CAN，已经正确启动。ID由调用者给出。本函数不改变任何真实电机控制模式。

```cpp
#include "fdcan.h"

HAL_StatusTypeDef Demo_FDCAN_Send(FDCAN_HandleTypeDef *hfdcan, uint16_t id, uint16_t value)
{
    if (id > 0x7FFU) { return HAL_ERROR; }
    uint8_t data[8] = {};
    data[0] = (uint8_t)(value >> 8);
    data[1] = (uint8_t)value;

    FDCAN_TxHeaderTypeDef header = {};
    header.Identifier = id;
    header.IdType = FDCAN_STANDARD_ID;
    header.TxFrameType = FDCAN_DATA_FRAME;
    header.DataLength = FDCAN_DLC_BYTES_2;
    header.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
    header.BitRateSwitch = FDCAN_BRS_OFF;
    header.FDFormat = FDCAN_CLASSIC_CAN;
    header.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
    header.MessageMarker = 0;
    return HAL_FDCAN_AddMessageToTxFifoQ(hfdcan, &header, data);
}
```

### 执行过程与预期现象

value=300 → 拆成01 2C → 设置帧头 → 复制并入队 → 等待总线仲裁 → 硬件传输 → 由对端应用解析。分析仪应在正确配置和ACK条件下观察到约定ID、2字节载荷；这里不是已测结果。

### 常见错误与练习

- 用if(status)表示成功：HAL_OK为0，应写status == HAL_OK。
- 只检查空闲数量，不检查实际发送结果。
- 把发送成功当成电机使能成功；后者需协议和反馈判断。
- 经典CAN下填写64字节DLC，或只改变数组长度却没改变控制器配置。

**问题：**为什么本例的局部data数组可以使用？

**答案：**此HAL调用在返回前已把数据复制到消息RAM；这与异步读取用户数组的UART DMA不同。

---

## 04 FDCAN FIFO 接收与中断回调

### 学习目标与问题场景

理解收到报文后，HAL并不会自动把数据转换为电机速度。报文需要从FIFO取出、确认类型和长度，再交给设备协议层。

### 函数1：HAL_FDCAN_GetRxFifoFillLevel

`HAL_FDCAN_GetRxFifoFillLevel(hfdcan, RxFifo)`：`hfdcan`选择实例，`RxFifo`选择FDCAN_RX_FIFO0或FIFO1；返回待取元素数量。

返回0表示当前为空，不等于控制器故障。FIFO数量属于瞬时查询结果，同一FIFO应有明确的消费者。

### 函数2：HAL_FDCAN_GetRxMessage

```c
HAL_FDCAN_GetRxMessage(hfdcan, RxLocation, pRxHeader, pRxData);
```

| 参数 | 方向和作用 |
|---|---|
| hfdcan | 输入：从哪个实例读取 |
| RxLocation | 输入：FIFO0/FIFO1或支持的接收缓冲区位置 |
| pRxHeader | 输出：接收帧头地址 |
| pRxData | 输出：接收数据数组，容量需覆盖可能收到的帧 |

**作用：**从硬件接收位置取出一帧并填回帧头和数据。返回HAL_OK后才使用本次输出；FIFO为空时调用失败不能直接认定为总线异常。

### 接收帧头字段

| 字段 | 读取后要判断什么 |
|---|---|
| Identifier | 是否为本设备或本业务所需的报文ID |
| IdType | 标准还是扩展ID |
| RxFrameType | 数据帧还是远程帧 |
| DataLength | 是否等于协议要求的DLC |
| FDFormat | 经典CAN还是CAN FD |
| BitRateSwitch | 收到的FD帧是否使用BRS |
| RxTimestamp | 控制器接收时间戳相关值，使用前需配置时间戳机制 |
| FilterIndex / IsFilterMatchingFrame | 匹配了哪条规则、是否来自全局非匹配接收路径 |

时间戳字段不是自动得到的绝对秒数；协议里的超时单位仍要自行定义。

### 函数3：HAL_FDCAN_RxFifo0Callback

```c
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs);
```

**参数：**`hfdcan`：触发实例；`RxFifo0ITs`：本次FIFO0事件位。

**作用：**由HAL中断流程调用。回调本身不会替代GetRxMessage；要主动取出待处理帧。若多个实例共用回调，先按句柄或Instance分发。

### 函数4：HAL_FDCAN_RxFifo1Callback

签名与FIFO0回调类似，第二个参数为FIFO1事件位。只有实际配置了FIFO1元素、路由和通知，它才构成有效接收链路。

### 简单示例：独立FIFO0回调

本例只有记录数值和计数，不控制电机。若工程已有同名HAL回调，应把逻辑接到已有分发中，不能重复定义。expected_id需要在启动接收前按实验协议设置。

```cpp
#include "fdcan.h"

static uint16_t expected_id;
static volatile uint16_t received_value;
static volatile uint32_t received_count;

extern "C" void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t events)
{
    if (hfdcan != &hfdcan1 || (events & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) == 0U) { return; }
    FDCAN_RxHeaderTypeDef header;
    uint8_t data[64];
    while (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0U)
    {
        if (HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &header, data) != HAL_OK) { break; }
        if (header.IdType != FDCAN_STANDARD_ID || header.Identifier != expected_id) { continue; }
        if (header.RxFrameType != FDCAN_DATA_FRAME || header.FDFormat != FDCAN_CLASSIC_CAN) { continue; }
        if (header.DataLength != FDCAN_DLC_BYTES_2) { continue; }
        received_value = ((uint16_t)data[0] << 8) | data[1];
        received_count = received_count + 1U;
    }
}
```

### 执行过程

接收中断 → 检查实例和事件 → 循环取帧 → 筛选ID、帧类型和DLC → 解析数值 → 更新统计。多设备项目应在筛选前分发到相应协议，不能把所有非本例帧都默默丢掉。

### 预期现象与边界

接收01 2C时received_value更新为300。这里只演示调试观察；volatile不提供多个字段的同步快照或完整并发保护。持续重负载时，应评估回调耗时及合理处理预算，避免中断长期占用CPU。

### 常见错误与练习

- 回调中长时间阻塞发送或等待，影响其他中断。
- FIFO回调和前台轮询同时取同一FIFO，导致报文随机被不同代码消费。
- 不检查DLC就访问data[7]，或把硬件管理缓冲区指针长期交给其他逻辑使用。

**问题：**为什么示例数组为64字节，但只解析2字节？

**答案：**数组用于容纳控制器可能返回的完整帧，业务只处理本协议声明的2字节。经典CAN仍最多8字节。
