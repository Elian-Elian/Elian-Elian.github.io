# 04 · 错误状态恢复、经典 CAN 与 CAN FD

---

## 05 FDCAN 状态、错误与恢复

### 学习目标与问题场景

把发送队列满、FIFO为空、没有ACK、错误被动和Bus-Off区分开；保留完整状态，再判断是软件资源、控制器状态还是总线问题。

### 函数1：HAL_FDCAN_GetState

`HAL_FDCAN_GetState(hfdcan)`：参数是句柄，返回HAL_FDCAN_StateTypeDef。HAL状态用于说明驱动阶段，不等于电机在线状态，也不等于完整的CAN协议错误状态。

### 函数2：HAL_FDCAN_GetError

`HAL_FDCAN_GetError(hfdcan)`：参数是句柄，返回HAL错误位组合。应结合哪一次操作失败一起记录，不要只打印固定值或单个LED状态。

### 函数3：HAL_FDCAN_GetProtocolStatus

```c
HAL_FDCAN_GetProtocolStatus(hfdcan, ProtocolStatus);
```

**参数：**`hfdcan`选择实例；`ProtocolStatus`是FDCAN_ProtocolStatusTypeDef输出地址。返回值表示本次查询是否成功，具体总线状态在输出结构体中。

| 输出字段 | 含义 |
|---|---|
| BusOff | 是否进入Bus-Off |
| ErrorPassive | 是否处于错误被动 |
| Warning | 错误计数是否到达警告条件 |
| LastErrorCode | 最近标称阶段协议错误 |
| DataLastErrorCode | FD变速数据阶段最近错误 |
| Activity | 控制器当前协议活动 |

部分状态寄存器包含读访问相关语义，应按芯片手册和本地HAL解释，不能把反复读取的每次变化都当成新故障。

### 函数4：HAL_FDCAN_GetErrorCounters

`HAL_FDCAN_GetErrorCounters(hfdcan, ErrorCounters)`：句柄加FDCAN_ErrorCountersTypeDef输出地址，读取TxErrorCnt、RxErrorCnt等。返回HAL状态；真正的计数在结构体内。

### 函数5：HAL_FDCAN_ErrorStatusCallback

`HAL_FDCAN_ErrorStatusCallback(hfdcan, ErrorStatusITs)`：参数分别为触发实例和事件位。需提前开启对应通知；回调中宜保存诊断并通知前台处理。

### 函数6：HAL_FDCAN_ErrorCallback

`HAL_FDCAN_ErrorCallback(hfdcan)`：由HAL处理相应错误时调用，可结合GetError读取原因。它与带ErrorStatusITs参数的状态回调不是同一个接口。

### 简单示例：保存诊断快照

```cpp
#include "fdcan.h"

struct Demo_CAN_Diagnostic
{
    uint32_t hal_error;
    FDCAN_ProtocolStatusTypeDef protocol;
    FDCAN_ErrorCountersTypeDef counters;
};

HAL_StatusTypeDef Demo_Read_Diagnostic(FDCAN_HandleTypeDef *hfdcan, Demo_CAN_Diagnostic *result)
{
    if (result == nullptr) { return HAL_ERROR; }
    result->hal_error = HAL_FDCAN_GetError(hfdcan);
    HAL_StatusTypeDef status = HAL_FDCAN_GetProtocolStatus(hfdcan, &result->protocol);
    if (status != HAL_OK) { return status; }
    return HAL_FDCAN_GetErrorCounters(hfdcan, &result->counters);
}
```

### 执行过程与判断顺序

| 现象 | 先确认 | 再检查 |
|---|---|---|
| 发送函数失败 | 返回值、HAL错误、发送FIFO空闲数、是否Start | 是否多个执行流同时发送 |
| 发送不断积压 | 挂起请求、协议错误与发送错误计数 | ACK、位速率、收发器及接线 |
| 分析仪有帧但程序没数据 | 过滤器、全局策略、FIFO填充数 | NVIC、IRQ处理、回调分发 |
| Bus-Off | 协议状态、事件、错误计数 | 总线根因与控制器恢复要求 |
| 控制器有帧但电机不动作 | 对端反馈、设备故障与使能状态 | 电机模式、ID、量程、单位和帧布局 |

### 恢复策略与安全边界

自动重发不等于Bus-Off恢复。控制器恢复还需要满足硬件协议要求，Stop/Start调用成功也不代表物理问题消失。用户命令应按应用策略失效，故障后不能凭旧的非零速度自动恢复运动。

当前工程在Bus-Off状态回调里执行HAL_FDCAN_Stop和Start；这是源码已有处理，不代表本教程已验证了真实总线恢复时序或重启后的电机安全行为。

### 练习与参考答案

**问题：**FIFO为空时GetRxMessage失败，是否一定是掉线？

**答案：**不是。FIFO为空是正常瞬时状态；设备掉线应按协议规定的有效反馈与超时判断。

---

## 06 经典 CAN、扩展帧与 CAN FD

### 学习目标与问题场景

区分“控制器叫FDCAN”“使用扩展ID”“一帧发64字节”和“启用BRS”这四件不同的事。

### 四个维度

| 维度 | 选项 | 控制字段 |
|---|---|---|
| 标识符格式 | 标准11位 / 扩展29位 | IdType和Identifier |
| 帧格式 | 经典CAN / CAN FD | 初始化FrameFormat及帧头FDFormat |
| 数据长度 | 经典0～8；FD支持更长长度 | DataLength及消息RAM容量 |
| 数据阶段位速率 | FD不变速 / FD使用BRS | BitRateSwitch及Data位时序 |

经典CAN也能使用扩展ID；CAN FD也能使用标准ID。把扩展ID改成29位，不会自动得到64字节能力。

### DLC与实际字节数

STM32 HAL 库中常见的 DLC 宏定义如下，实际编码时应直接使用宏名，不要硬编码移位或魔数。

| 实际字节数 | 宏 | 本地编码 |
|---|---|---|
| 0～8 | FDCAN_DLC_BYTES_0～8 | 0～8 |
| 12 | FDCAN_DLC_BYTES_12 | 9 |
| 16 | FDCAN_DLC_BYTES_16 | 10 |
| 20 | FDCAN_DLC_BYTES_20 | 11 |
| 24 | FDCAN_DLC_BYTES_24 | 12 |
| 32 | FDCAN_DLC_BYTES_32 | 13 |
| 48 | FDCAN_DLC_BYTES_48 | 14 |
| 64 | FDCAN_DLC_BYTES_64 | 15 |

例如10字节应用数据不能直接选择“10字节FD长度”，需要按协议选择可用的数据长度并约定剩余字节如何填充。填充字节不能被接收端误解析成新字段。

### 与FD有关的函数和参数

#### HAL_FDCAN_Init

参数为句柄。切换FD时应核对Init.FrameFormat、DataPrescaler/DataTimeSeg1/DataTimeSeg2/DataSyncJumpWidth、TxElmtSize和接收元素大小，并重新计算消息RAM占用。

#### HAL_FDCAN_AddMessageToTxFifoQ

参数仍为句柄、发送帧头和载荷。FD帧头中FDFormat选择FDCAN_FD_CAN，BitRateSwitch按双方约定选择ON或OFF，DataLength使用合法FD长度宏。接口名字没有变，但前提配置已经不同。

#### HAL_FDCAN_GetRxMessage

参数仍为句柄、接收位置、帧头输出和数据输出。接收区容量必须足够，解析前检查FDFormat和DLC；不能只检查Identifier。

### 简单示例：只解析两字节经典CAN

```cpp
#include "fdcan.h"

bool Demo_Read_Classic_U16(const FDCAN_RxHeaderTypeDef &header, const uint8_t *data, uint16_t *value)
{
    if (data == nullptr || value == nullptr) { return false; }
    if (header.RxFrameType != FDCAN_DATA_FRAME) { return false; }
    if (header.FDFormat != FDCAN_CLASSIC_CAN) { return false; }
    if (header.DataLength != FDCAN_DLC_BYTES_2) { return false; }
    *value = ((uint16_t)data[0] << 8) | data[1];
    return true;
}
```

本函数只检查格式和长度，调用者还要筛选ID。它体现的是接收解析边界，不是在当前电机总线上尝试启用FD。

### 配置步骤与预期边界

1. 确认所有会参与通信的节点及收发器支持目标FD模式，不能默认旧经典CAN节点能容忍FD帧。
2. 确认仲裁位时序、FD数据位时序、BRS约定及必要的收发延迟补偿条件。
3. 在CubeMX调整格式、元素大小、消息RAM资源和中断配置后重新生成，再检查手写驱动。
4. 修改双方应用协议的长度和填充约定，在独立总线实验通过后再考虑接入设备。

### 常见错误与练习

> **实战提醒**：市面上许多常见电机与电调（如大疆、达妙、VESC 等默认固件）工作在经典 CAN（8 字节）模式下。切勿在未确认对端协议支持的情况下擅自改为 CAN FD 报文格式或修改数据长度。

**问题：**FDCAN_EXTENDED_ID、FDCAN_CLASSIC_CAN、FDCAN_DLC_BYTES_8能一起使用吗？

**答案：**可以，表示29位扩展ID的经典CAN数据帧，数据长度8字节。
