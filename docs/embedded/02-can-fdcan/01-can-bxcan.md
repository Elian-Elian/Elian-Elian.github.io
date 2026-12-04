# 01 · CAN 总线基础与传统 bxCAN

---

## 01 总线、帧与位时序

### 学习目标与问题场景

理解“主控给某个电机发一个数”需要解决的三个问题：线路能否通信、报文是什么类型、数据代表什么。软件提交成功与电机执行成功是不同阶段。

### CAN、bxCAN和FDCAN

| 名称 | 作用 | 对应软件 |
|---|---|---|
| CAN | 规定仲裁、帧、校验、ACK和错误处理等链路规则 | 不直接规定电机的业务数据 |
| bxCAN | 一类STM32 CAN控制器 | HAL_CAN_* |
| FDCAN | 支持经典CAN/CAN FD的控制器，能力由型号决定 | HAL_FDCAN_* |
| 电机协议 | 规定控制模式、ID、载荷布局和物理量换算 | 达妙MIT、VESC等 |

同一CAN总线上的节点共享报文。ID首先是报文标识符，并参与仲裁；协议也可以把其中一些位定义为设备地址。不能只凭ID字段名推断电机编号。

### 帧的关键字段

| 字段 | 含义 | 例子 |
|---|---|---|
| 标准或扩展格式 | 标准ID为11位，扩展ID为29位 | 0～0x7FF；0～0x1FFFFFFF |
| 数据或远程帧 | 数据帧携带载荷；经典CAN远程帧请求数据 | 电机常使用数据帧 |
| DLC | 数据长度编码 | 经典CAN有效数据最多8字节 |
| Data | 位置、速度、电流等数据的字节 | 具体布局由业务协议规定 |
| CRC与ACK | 链路校验和接收应答 | 通常由CAN控制器处理 |

扩展帧描述ID位数；CAN FD描述帧格式与数据场能力，两者不能混为一谈。CAN FD不支持经典CAN远程帧。

### 仲裁、过滤与ACK

显性位0优先于隐性位1。对于同一格式的数据帧，较小ID通常先赢得仲裁；完整判断还与帧格式和仲裁字段有关。仲裁失败是正常让路，不等于报文损坏。

接收过滤器决定本节点保存哪些帧，不会让其他节点看不到总线上的报文，也不减少这些帧已占用的总线时间。

ACK表示有其他节点正确接收了链路帧，并不表示目标应用完成解析或电机已执行。静默监听节点一般不提供ACK。内部回环成功也不能证明收发器与接线正确。

### 接线与配置步骤

1. MCU的FDCAN_TX/RX接CAN收发器的逻辑侧，收发器总线侧接CANH/CANL。
2. 普通常见高速CAN采用线型主干与短支线，两端按收发器和总线设计匹配，常见终端为各120Ω。不能给每个节点都随意加一个终端。
3. 核对参考地、供电、电平、共模范围以及隔离方案；不能把CANH/CANL当作TTL TX/RX。
4. 双方位速率和采样配置需要兼容；先在独立实验中连接两个正常节点验证。

### 位时序参数怎样理解

对本地H7 FDCAN HAL的标称参数，可按下面公式计算：

```text
标称位速率 = FDCAN内核时钟 / [NominalPrescaler × (1 + NominalTimeSeg1 + NominalTimeSeg2)]
采样点比例 = (1 + NominalTimeSeg1) / (1 + NominalTimeSeg1 + NominalTimeSeg2)
```

其中1为同步段，Seg1/Seg2单位为时间量子，SJW限制重同步时能调整的量。SJW不是额外加在分母中的固定一段。

例如假设内核时钟为80MHz、分频为10、Seg1为13、Seg2为2，则得到500kbit/s、采样点87.5%。这是教学计算，不能当成当前工程的实际时钟配置。

### 简单解析示例

假设双方约定：两字节、大端、无符号整数。以下函数只解析数据，不接触总线。

```cpp
#include <stdint.h>

uint16_t Read_U16_BE(const uint8_t *data)
{
    return ((uint16_t)data[0] << 8) | data[1];
}
```

输入 `01 2C` 得到300；输入 `00 64` 得到100。单位、比例、有无符号位仍由协议规定。

### 常见错误

- 把ID直接当设备地址，把扩展帧当CAN FD。
- 用“500k”直接推断每秒能发多少帧，忽略帧头、CRC、填充位、帧间隔与重发。
- 只有一个正常模式节点却期待得到ACK。
- 认为过滤器拒收某帧就可以降低总线负载。

### 练习与参考答案

**问题：**另一节点ACK了控制报文，能否认为目标电机已经转到指定位置？

**答案：**不能。至少还需要协议确认、反馈状态和控制效果的判断。

---

## 02 传统 bxCAN 函数与收发

### 学习目标与接口边界

阅读传统参考工程时，能把初始化、过滤、邮箱发送与FIFO接收串起来。本章适用于具备bxCAN的芯片，H723不能直接使用这里的CAN_HandleTypeDef和HAL_CAN接口。

### 函数1：HAL_CAN_Init

```c
HAL_CAN_Init(hcan);
```

**参数：**`hcan`：CAN句柄指针，其Init成员保存分频、工作模式、位段和自动重发等配置。

**作用：**初始化控制器。通常由CubeMX生成的MX_CANx_Init调用。返回HAL状态，不代表总线已启动。

### 函数2：HAL_CAN_ConfigFilter

```c
HAL_CAN_ConfigFilter(hcan, filter);
```

**参数：**`hcan`：实例句柄；`filter`：CAN_FilterTypeDef配置指针。

**作用：**设置接收规则。常用字段如下：

| 字段 | 含义 |
|---|---|
| FilterBank | 使用哪个滤波器组，范围按芯片资源确定 |
| FilterMode | 掩码模式或列表模式 |
| FilterScale | 16位或32位过滤尺度 |
| FilterIdHigh / FilterIdLow | 按控制器格式装入的ID字段 |
| FilterMaskIdHigh / FilterMaskIdLow | 掩码或另一组ID字段 |
| FilterFIFOAssignment | 匹配后送FIFO0或FIFO1 |
| FilterActivation | 是否启用过滤器 |
| SlaveStartFilterBank | 部分双bxCAN芯片共享过滤器时的分界 |

不能把H7 FDCAN的FilterID1原样填入bxCAN的FilterIdHigh。后者涉及ID、IDE、RTR位的编码和移位，必须按型号手册及HAL规则配置。

### 函数3：HAL_CAN_Start

`HAL_CAN_Start(hcan)`：参数为句柄，作用是使控制器开始工作，返回HAL状态。

### 函数4：HAL_CAN_Stop

`HAL_CAN_Stop(hcan)`：参数为句柄，作用是停止控制器；不等同于已经向电机发送失能命令。

### 函数5：HAL_CAN_ActivateNotification

`HAL_CAN_ActivateNotification(hcan, notifications)`：`hcan`选择实例；`notifications`为事件位组合，例如CAN_IT_RX_FIFO0_MSG_PENDING。作用是开启事件通知，还需NVIC和IRQ入口配合。

### 函数6：HAL_CAN_AddTxMessage

```c
HAL_CAN_AddTxMessage(hcan, pHeader, aData, pTxMailbox);
```

| 参数 | 方向与作用 |
|---|---|
| hcan | 输入：发送实例 |
| pHeader | 输入：CAN_TxHeaderTypeDef帧头地址 |
| aData | 输入：载荷缓冲区 |
| pTxMailbox | 输出：本次所用邮箱标识，传变量地址 |

返回HAL_OK只表示报文已进入发送邮箱。邮箱标识通常作为掩码供查询和中止接口使用，不应一律当作连续的0、1、2编号。

### 函数7：HAL_CAN_GetTxMailboxesFreeLevel

`HAL_CAN_GetTxMailboxesFreeLevel(hcan)`：参数是句柄，返回空闲邮箱数量。查询后仍需检查实际入邮箱结果。

### 函数8：HAL_CAN_GetRxFifoFillLevel

`HAL_CAN_GetRxFifoFillLevel(hcan, fifo)`：`fifo`选择CAN_RX_FIFO0或CAN_RX_FIFO1；返回待取报文数。

### 函数9：HAL_CAN_GetRxMessage

`HAL_CAN_GetRxMessage(hcan, fifo, pHeader, aData)`：选择实例和FIFO，把一帧的帧头、载荷写入两个输出缓冲区；返回HAL状态。接收数组通常准备8字节。

### 函数10：HAL_CAN_RxFifo0MsgPendingCallback

`HAL_CAN_RxFifo0MsgPendingCallback(hcan)`：参数表示触发实例，是用户实现、由HAL调用的接收回调。在回调里继续用GetRxMessage取帧。

### 函数11：HAL_CAN_GetError与错误回调

`HAL_CAN_GetError(hcan)`返回HAL错误位；`HAL_CAN_ErrorCallback(hcan)`由HAL在相应错误事件中调用。自动重发、自动Bus-Off管理和应用安全恢复是不同层次。

### 简单发送与接收解析示例

前提：独立bxCAN工程已完成位时序、过滤器与启动。`id`由调用者传入，双方约定两字节大端数值。本例使用轮询取帧，同一FIFO不要再由其他回调同时消费。

```c
#include "can.h"

HAL_StatusTypeDef Demo_CAN_Send(CAN_HandleTypeDef *hcan, uint16_t id, uint16_t value)
{
    if (id > 0x7FFU) { return HAL_ERROR; }
    CAN_TxHeaderTypeDef header = {0};
    uint32_t mailbox;
    uint8_t data[8] = {0};
    data[0] = (uint8_t)(value >> 8);
    data[1] = (uint8_t)value;
    header.StdId = id;
    header.IDE = CAN_ID_STD;
    header.RTR = CAN_RTR_DATA;
    header.DLC = 2;
    header.TransmitGlobalTime = DISABLE;
    return HAL_CAN_AddTxMessage(hcan, &header, data, &mailbox);
}

uint8_t Demo_CAN_Read(CAN_HandleTypeDef *hcan, uint16_t expected_id, uint16_t *value)
{
    CAN_RxHeaderTypeDef header;
    uint8_t data[8];
    if (value == NULL || HAL_CAN_GetRxFifoFillLevel(hcan, CAN_RX_FIFO0) == 0U) { return 0; }
    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &header, data) != HAL_OK) { return 0; }
    if (header.IDE != CAN_ID_STD || header.RTR != CAN_RTR_DATA) { return 0; }
    if (header.StdId != expected_id || header.DLC != 2U) { return 0; }
    *value = ((uint16_t)data[0] << 8) | data[1];
    return 1;
}
```

### 执行过程与预期现象

发送value=300会产生01 2C。接收端先核对ID、IDE、RTR和DLC，再恢复300。读函数会消费并丢弃不符合本例协议的帧；它适用于独立实验，不适合直接接管多设备总线。

### 常见错误与练习

不能因为返回0就认为接收控制器出错：本例返回0也可能只是FIFO为空或帧不匹配。正式驱动应分别记录这些情况。

**问题：**为什么不在H723工程里直接编译本例？

**答案：**它使用bxCAN类型与接口，H723项目应使用FDCAN版本。bxCAN示例未作本地F4编译或上板验证。
