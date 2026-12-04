# 05 · Robocon 工程调用链与收发实验

---

## 01 Robocon-Elian 实际 CAN 调用链

### 学习目标与问题场景

同一个工程里有MX_FDCAN1_Init、CAN_Init、CAN1_Callback和电机CAN_RxCpltCallback，它们分属不同层，不能因为名字相似就当成重复初始化或重复接收。

### 已配置与已接入业务

| 实例 | CubeMX配置 | 主任务中注册的业务接收 |
|---|---|---|
| FDCAN1 | 经典CAN、标准过滤器资源 | CAN_Init注册CAN1_Callback，分发达妙反馈 |
| FDCAN2 | 有生成的初始化与资源配置 | 当前主任务未像CAN1/CAN3那样注册接收业务 |
| FDCAN3 | 经典CAN、标准及扩展过滤器资源 | CAN_Extended_Init注册CAN3_Callback，分发VESC反馈 |

FDCAN2“存在句柄、执行MX初始化”与“主控制链已注册并使用”不是同一种状态。这里按主任务实际注册情况描述，不把保留函数当成已运行任务。

### 函数1：CAN_Init

```cpp
CAN_Init(&hfdcan1, CAN1_Callback);
```

| 参数 | 作用 |
|---|---|
| hfdcan | 绑定FDCAN实例 |
| Callback_Function | 保存业务函数地址，收到帧后再调用 |

函数内部绑定管理对象、配置标准帧全通掩码规则、开启通知、调用HAL_FDCAN_Start。返回类型是void，调用者不能通过返回值知道内部哪一步失败。

“全通”是当前标准帧ID掩码为0；不表示所有格式和所有全局策略都无条件接受。标准过滤配置的远程帧策略为FDCAN_FILTER_REMOTE，与注释里“全部拒绝”不完全相同。

### 函数2：CAN_Extended_Init

`CAN_Extended_Init(hfdcan, Callback_Function)`：参数含义相同，使用扩展帧过滤规则，当前用于FDCAN3。标准和扩展规则分属不同资源，不能仅换函数名而忽略Init.ExtFiltersNbr。

### 函数3：CAN_Transmit_Data

```cpp
CAN_Transmit_Data(hfdcan, ID, Data, Length);
```

| 参数 | 含义 |
|---|---|
| hfdcan | 发送实例 |
| ID | 标准ID，协议规定 |
| Data | 载荷数组地址 |
| Length | 当前实现直接赋给tx_header.DataLength |

作用：构造经典CAN标准数据帧并调用HAL入队。函数返回uint8_t形式的HAL状态，应显式与HAL_OK比较。

当前本地0～8字节DLC宏值与字节数一致，所以工程传8可工作；这不是跨版本通用保证。函数也没有为所有非法长度和ID做完整输入校验，不应从签名推断它已自动限幅。

### 函数4：CAN_Transmit_Extended_Data

参数同上，但ID为29位扩展ID，Length明确按0～8字节处理。内部查表转换DLC，长度超过8时返回HAL_ERROR，帧格式仍然是经典CAN。

### 回调链与数据所有权

```text
FDCAN中断入口
  → HAL_FDCAN_IRQHandler
  → HAL_FDCAN_RxFifo0Callback
  → HAL_FDCAN_GetRxMessage循环取帧
  → 更新CAN管理对象中的帧头、数据和时间戳
  → CAN1_Callback / CAN3_Callback
  → 对应电机对象的CAN_RxCpltCallback
```

CAN1业务回调先检查标准数据帧，再按达妙反馈ID分发。CAN3先检查扩展数据帧，再按Identifier低8位选择VESC对象；扩展ID的其他位如何解释，继续由VESC协议层处理。

业务回调里的Buffer参数被标记未直接使用，不等于反馈数据被丢弃：具体设备驱动还可通过绑定的CAN管理对象读取刚填入的Rx_Buffer。管理缓冲区会在后续帧到来时复用，不能把其地址当成永久快照。

### 简单调用与判断示例

以下为独立封装的调用方式，id和data已由实际协议准备：

```cpp
#include "1_Middleware/Driver/CAN/drv_can.h"

bool Demo_Submit(FDCAN_HandleTypeDef *hfdcan, uint16_t id, uint8_t *data)
{
    return CAN_Transmit_Data(hfdcan, id, data, 8) == HAL_OK;
}
```

返回true只表明这次提交被HAL接受；设备在线、故障、使能和执行效果应另外判断。

### 现有周期函数与错误处理

drv_can.cpp保留TIM_100us_CAN_PeriodElapsedCallback和TIM_1ms_CAN_PeriodElapsedCallback。函数名说明设计用途，不足以证明当前任务以该周期调用；应继续查任务调度入口。不要把里面保留的发送示例当成全部电机都按1ms在运行。

当前HAL_FDCAN_ErrorStatusCallback在BUS_OFF事件中执行Stop/Start。没有因此证明总线根因被消除，恢复过程中也必须维持应用掉线保护。

### 配置步骤、常见错误与练习

阅读顺序建议：Core/Src/fdcan.c → drv_can.h/.cpp → tsk_config_and_callback.cpp → 具体电机驱动。修改外设配置前同时检查.ioc、main.h和生成源文件。

**问题：**为什么CAN_Init接收函数指针，而不在内部写死所有电机解析？

**答案：**驱动负责通用收发，业务回调负责设备分发，电机类负责协议解析。保留这条已有调用链更容易对照参考工程阅读。

---

## 02 完整 FDCAN 两字节收发实验

### 学习目标与问题场景

在独立H723工程中，用同一组函数完成过滤器配置、启动、发送数值、接收和解析。双方约定为标准数据帧、经典CAN、两字节大端无符号数。

### 函数、参数与作用

| 函数 | 参数 | 作用与返回值 |
|---|---|---|
| Demo_FDCAN_Start(hfdcan, expected_id) | `hfdcan`：已完成MX初始化的句柄；`expected_id`：要接收的11位ID。 | 配置过滤器0、拒绝非匹配及远程帧，然后Start；返回HAL状态。 |
| Demo_FDCAN_Send(hfdcan, id, value) | `hfdcan`：句柄；`id`：发送ID；`value`：待编码的16位数。 | 拆成两个字节、填写经典CAN帧头并入队；返回HAL状态。 |
| Demo_FDCAN_Read(hfdcan, expected_id, value) | `hfdcan`：句柄；`expected_id`：所需ID；`value`：输出变量地址。 | 消费FIFO0一帧并校验后解析；HAL_OK为解析成功，HAL_BUSY为暂时无匹配结果，其他为错误。 |

这些Demo函数由本教程定义，不是HAL标准接口。Read采用HAL_BUSY表达实验中的“暂无匹配结果”，不是声称HAL底层每种不匹配都返回BUSY。

### 配置步骤

1. 新建或使用独立CubeMX H723教学工程，配置FDCAN1时钟、引脚和位时序，与实验对端一致。
2. 使用经典CAN模式，至少分配1个标准过滤器、FIFO0接收元素和发送FIFO元素，数据区至少8字节。
3. 本例采用轮询接收，不开启FIFO0新报文中断，不接入另一个同时取FIFO的驱动。
4. 正常总线实验要有正确接线、匹配终端及能够ACK的对端；也可先用内部回环验证软件，但回环不证明物理总线可用。
5. 两端按实验约定设置ID，初次实验只交换数值，不接电机功率控制。

### 完整示例代码

下面一段可作为独立C++翻译单元，依赖CubeMX生成的fdcan.h。它不修改生成代码，不定义HAL全局回调。

```cpp
#include "fdcan.h"

HAL_StatusTypeDef Demo_FDCAN_Start(FDCAN_HandleTypeDef *hfdcan, uint16_t expected_id)
{
    if (hfdcan == nullptr || expected_id > 0x7FFU) { return HAL_ERROR; }
    FDCAN_FilterTypeDef filter = {};
    filter.IdType = FDCAN_STANDARD_ID;
    filter.FilterIndex = 0;
    filter.FilterType = FDCAN_FILTER_MASK;
    filter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    filter.FilterID1 = expected_id;
    filter.FilterID2 = 0x7FFU;
    HAL_StatusTypeDef status = HAL_FDCAN_ConfigFilter(hfdcan, &filter);
    if (status != HAL_OK) { return status; }
    status = HAL_FDCAN_ConfigGlobalFilter(hfdcan, FDCAN_REJECT, FDCAN_REJECT,
                                          FDCAN_REJECT_REMOTE, FDCAN_REJECT_REMOTE);
    if (status != HAL_OK) { return status; }
    return HAL_FDCAN_Start(hfdcan);
}

HAL_StatusTypeDef Demo_FDCAN_Send(FDCAN_HandleTypeDef *hfdcan, uint16_t id, uint16_t value)
{
    if (hfdcan == nullptr || id > 0x7FFU) { return HAL_ERROR; }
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

HAL_StatusTypeDef Demo_FDCAN_Read(FDCAN_HandleTypeDef *hfdcan, uint16_t expected_id, uint16_t *value)
{
    if (hfdcan == nullptr || value == nullptr || expected_id > 0x7FFU) { return HAL_ERROR; }
    if (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) == 0U) { return HAL_BUSY; }
    FDCAN_RxHeaderTypeDef header;
    uint8_t data[64];
    HAL_StatusTypeDef status = HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &header, data);
    if (status != HAL_OK) { return status; }
    if (header.IdType != FDCAN_STANDARD_ID || header.Identifier != expected_id) { return HAL_BUSY; }
    if (header.RxFrameType != FDCAN_DATA_FRAME || header.FDFormat != FDCAN_CLASSIC_CAN) { return HAL_BUSY; }
    if (header.DataLength != FDCAN_DLC_BYTES_2) { return HAL_BUSY; }
    *value = ((uint16_t)data[0] << 8) | data[1];
    return HAL_OK;
}
```

### 执行过程

MX_FDCAN1_Init完成 → Start函数配置过滤并启动 → Send将300拆为01 2C并提交 → 对端接收，或内部回环接收 → 前台Read取帧 → 校验ID、类型和长度 → 得到300。

正常总线的发送端不会因为自己发了一帧就自动在自己的接收FIFO得到该帧。若要观察本机接收结果，对端应按协议发回响应，或者使用配置好的内部回环模式。

### 预期现象与检查方法

| 输入或事件 | 预期 |
|---|---|
| value=300 | 载荷01 2C |
| value=0 | 载荷00 00 |
| value=65535 | 载荷FF FF |
| FIFO为空 | Read返回HAL_BUSY，不更新value |
| ID、类型或DLC不匹配 | 消费当前帧但不更新value |
| HAL取帧失败 | 原样返回失败状态，不解析旧缓冲区 |

这是软件行为预期。编译只检查接口与语法，不证明中断、收发器、电气连接或真实设备协议兼容。

### 常见错误与练习

本例Start覆盖过滤器0和全局策略，Read会丢弃非匹配帧，所以只用于独立教学工程。正式多设备项目继续使用已有驱动分发链。不要在已有CAN_Init之后再无条件重复Start。

**问题：**把value换成负数，是否可以直接沿用这个协议？

**答案：**不能直接改变接口含义。当前是uint16_t无符号数，带符号编码、缩放和单位需要双方另行约定。
