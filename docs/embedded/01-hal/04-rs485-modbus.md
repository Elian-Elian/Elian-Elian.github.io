# 06 RS485（以 Modbus RTU 为简单示例）

## 学习目标与使用场景

分清RS485电气层、UART收发与Modbus报文；读一个寄存器并校验地址、功能码和CRC。

RS485 规定电气传输方式，不规定地址、功能码和寄存器含义。STM32 通常使用 UART 加 RS485 收发器；Modbus RTU 是可运行在 RS485 上的一种协议，也可以使用自定义协议。

## 协议简介：电气层、字符与报文

RS485 规定差分驱动和接收的电气特性；UART 负责串行字符；Modbus RTU 规定地址、功能码、数据、CRC 和时序。RS485 上也能运行自定义协议，不能看到 RS485 就假定一定是 Modbus。

| 信号 | 用途 |
| --- | --- |
| A、B | 共享差分线对；不同厂商命名和正负标注可能不同，应核对收发器手册和差分极性。 |
| DI、RO | 收发器逻辑侧的发送输入、接收输出，分别接 MCU TX、RX。 |
| DE、/RE | 常见发送使能、低有效接收使能；接法与有效状态看电路。 |
| 参考与屏蔽 | 按共模范围、接地和隔离设计连接，不把差分理解为任何场景都无需参考。 |

常见二线 RS485 为共享总线、半双工，同一时刻只允许一个驱动器发送；四线方式使用两对差分线，可组成全双工。数据线数量通常不计电源、参考地和屏蔽。典型总线主干两端终端匹配，偏置用于确定空闲电平，是否内置要查器件，不能所有节点都重复安装。节点数量取决于收发器负载和网络设计。

## Modbus RTU 的一帧

RTU 通常采用 8 位数据；典型格式为 8E1，无校验时规范要求额外停止位以保持字符长度。实际设备设置仍须双方一致。一个字符的起止位与一整条 Modbus 报文是不同层次。

| 字段 | 含义 |
| --- | --- |
| 从站地址 | 通常 1～247；0 为广播，广播不应期待正常响应。 |
| 功能码 | 例如 03 读取保持寄存器；异常响应为原功能码置最高位。 |
| 数据 | 请求和响应格式不同，寄存器地址/数量/值通常高字节先传。 |
| CRC16 | 对地址、功能码和数据计算，结果低字节先发送。 |
| 静默间隔 | 帧之间至少 3.5 字符时间；帧内超过 1.5 字符的中断间隔需按规范判无效。 |

以地址 1、读保持寄存器偏移 0、数量 1 为例，请求 01 03 00 00 00 01 84 0A：前六字节参与 CRC，结果为 0x0A84，线上先 84 再 0A。若寄存器值为 10，响应为 01 03 02 00 0A 38 43；02 是数据字节数，00 0A 是寄存器值，38 43 是 CRC。寄存器的物理意义、比例和编号偏移必须查设备手册。

CRC 使用初值 0xFFFF、反射多项式 0xA001；不能用工程 UART7 的 CCITT-FALSE 算法替代。波特率高于 19200 时，规范建议固定 t1.5=750μs、t3.5=1.75ms。UART IDLE 往往约一个字符时间，只能提供接收线索，不自动满足 RTU 的帧间隔判定。DMA 搬运完成也不等于最后停止位已离开引脚；释放 DE 要依据 UART TC 完成和收发器时序。

## 常用函数：函数、参数与作用

### 1. `HAL_RS485Ex_Init(huart, polarity, assertion_time, deassertion_time)`

**参数：**UART 句柄、DE 有效电平、发送前 DE 提前时间、发送后 DE 保持时间。

**作用：**配置硬件自动 DE。时间参数以采样时间为单位，取值与过采样设置相关，不是毫秒。需芯片、引脚复用及电路均支持。

### 2. `HAL_GPIO_WritePin(port, pin, state)`

**参数：**方向控制 GPIO 端口、引脚、输出电平。

**作用：**无自动 DE 时，手动控制收发器 DE 和 `/RE`。有效电平必须查收发器手册与原理图；不能统一假定高发低收。

### 3. `HAL_UART_Transmit(huart, data, length, timeout)`

**参数：**UART 句柄、发送数据、字节数、超时毫秒数。

**作用：**阻塞发送 RS485 报文。本地 H7 HAL 在成功返回前等待 UART TC，可在成功后切回接收方向。

### 4. `HAL_UART_Receive(huart, data, length, timeout)`

**参数：**句柄、接收缓冲区、预期字节数、超时。

**作用：**阻塞接收；适合长度已知的简单请求应答实验。

### 5. `HAL_UART_Transmit_DMA(huart, data, length)` / `HAL_UART_TxCpltCallback(huart)`

**参数：**前者为句柄、发送缓冲区、长度；后者为完成事件的句柄。

**作用：**异步发送并处理完成。普通 DMA 发送时，应在 UART 发送完成后释放方向，不能把 DMA 搬完数据等同于最后停止位发完。

### 6. `__HAL_UART_GET_FLAG(huart, UART_FLAG_TC)`

**参数：**句柄、发送完成标志。

**作用：**读取 UART 物理发送完成标志。这是宏；`TXE`/发送 FIFO 空和 `TC` 含义不同。

### 7. `HAL_UARTEx_ReceiveToIdle_DMA(huart, data, capacity)`

**参数：**句柄、接收缓冲区、容量。

**作用：**接收不定长片段。UART IDLE 通常约为一个字符时间，不能直接当作 Modbus RTU 的帧间静默时间。

### 8. `Modbus_CRC16(data, length)`（下面示例自定义）

**参数：**待校验字节、字节数。

**作用：**计算 Modbus RTU CRC16，初值 `0xFFFF`、右移多项式 `0xA001`，发送时低字节在前。它不是 HAL 函数，也不是工程 UART7 的 CCITT-FALSE CRC。

## 简单示例：主机读一个保持寄存器，解析返回值

### 配置步骤

1. 按实际原理图接入UART与RS485收发器，核对供电、电平、A/B标识及参考地。
2. 确认DE与/RE的接法，实现示例声明的RS485_SetTransmit，不能猜引脚或有效电平。
3. 核对从站地址、波特率、串口格式与寄存器地址；一次只发起一个事务，并满足RTU静默时间。

### 报文约定与示例代码

请求：`从站地址 03 寄存器高 寄存器低 00 01 CRC低 CRC高`。  
正常响应：`从站地址 03 02 数值高 数值低 CRC低 CRC高`。  
例如响应中的数据区为 `01 2C`，寄存器值就是 300。

前提：独立实验仅一个主机请求在途、无其他发送者使用该 UART；串口参数与从站一致。调用前确保上次事务已结束并满足帧间静默，清楚处理残留或超时响应。下面函数只处理正常的单寄存器响应，异常响应与完整 RTU 定时组帧留给正式协议层。

```c
#include "usart.h"

/* 由使用者按实际 DE、/RE 电路实现；1为发送，0为接收，不指定引脚和电平。 */
void RS485_SetTransmit(uint8_t transmit);

static uint16_t Modbus_CRC16(const uint8_t *data, uint16_t length)
{
    uint16_t crc = 0xFFFF;
    for (uint16_t i = 0; i < length; i++)
    {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; bit++)
        {
            crc = (crc & 1) ? (uint16_t)((crc >> 1) ^ 0xA001) : (uint16_t)(crc >> 1);
        }
    }
    return crc;
}

HAL_StatusTypeDef RS485_Demo_Read(UART_HandleTypeDef *huart, uint8_t slave,
                                uint16_t reg, uint16_t *value)
{
    if (value == NULL || slave == 0 || slave > 247) { return HAL_ERROR; }
    uint8_t tx[8] = {slave, 0x03, (uint8_t)(reg >> 8), (uint8_t)reg, 0, 1, 0, 0};
    uint8_t rx[7];
    uint16_t crc = Modbus_CRC16(tx, 6);
    tx[6] = (uint8_t)crc;
    tx[7] = (uint8_t)(crc >> 8);

    RS485_SetTransmit(1);
    /* 如收发器需要 DE 建立等待，在方向函数内按手册实现。 */
    HAL_StatusTypeDef status = HAL_UART_Transmit(huart, tx, sizeof(tx), 100);
    if (status != HAL_OK)
    {
        HAL_UART_AbortTransmit(huart);
        RS485_SetTransmit(0);
        return status;
    }
    RS485_SetTransmit(0);

    status = HAL_UART_Receive(huart, rx, sizeof(rx), 200);
    if (status != HAL_OK) { return status; }
    if (rx[0] != slave || rx[1] != 0x03 || rx[2] != 2) { return HAL_ERROR; }
    crc = Modbus_CRC16(rx, 5);
    if (rx[5] != (uint8_t)crc || rx[6] != (uint8_t)(crc >> 8)) { return HAL_ERROR; }

    *value = ((uint16_t)rx[3] << 8) | rx[4];
    return HAL_OK;
}
```

**解析顺序：**先确认接收成功，再检查地址、功能码、字节数、CRC，最后拼接数值。Modbus 的寄存器字段通常高字节先发，但 RTU CRC 低字节先发。寄存器说明中的 `40001` 等编号，不应未经换算就填入报文地址；按设备手册核对实际地址。

**本例边界：**异常响应如功能码 `0x83` 通常只有 5 字节，本例定长等待 7 字节会超时，不会把它误认为正常值。正式版本应识别异常码、响应长度、超时残留和总线时序。RTU 帧间至少静默 3.5 字符时间；大于 19200 bit/s 时规范建议采用固定 t1.5=750μs、t3.5=1.75ms，不能一律用 UART IDLE 代替。[Modbus 串行规范 V1.02](https://modbus.org/docs/Modbus_over_serial_line_V1_02.pdf)

**对照本工程：**目前 `Core`、`User_File` 中未找到已接入的 RS485 方向控制与 Modbus 驱动。上述是通用教学示例，需要先在 CubeMX 配置实际 UART、DMA/中断或 DE 引脚，再对照收发器供电、电平和接线实现方向函数。

### 执行过程

组8字节请求 → 计算并填入CRC → 切发送方向 → 等UART物理发送完成 → 切接收 → 收正常响应 → 校验 → 提取寄存器值。

### 预期现象与验证边界

使用示例约定的有效载荷时，应能解析出300；I²C与SPI真实返回值由器件决定，不能假定硬件必然返回该数据。

上述为代码推导的预期，未作物理板验证。代码仍为独立教学片段，未加入机器人固件目标。

## 常见错误

- 把RS485当成固定报文协议：应用数据格式由Modbus或自定义协议决定。
- DMA搬运完成就释放DE：最后数据可能仍在UART中。
- 用CCITT-FALSE代替Modbus CRC：参数不同，校验无法通过。
- 用一次UART IDLE直接认定RTU帧结束：还需满足RTU时序。

## 练习与参考答案

**问题：**为什么寄存器数据01 2C与CRC的发送顺序不同？

**答案：**Modbus寄存器字段按高字节在前编码，而RTU CRC规定低字节先发，应分别处理。

---

## 本章分支

| 顺序 | 分支 | 重点 |
|---|---|---|
| 01 | [UART 收发与方向控制](06_RS485与ModbusRTU/01_UART与方向控制.md) | RS485是电气层，DE有效电平和A/B接线必须查实际收发器。 |
| 02 | [IT/DMA 发送与 TC](06_RS485与ModbusRTU/02_ITDMA与TC.md) | DMA搬运完成不等于物理线路最后一位已经发完，释放DE要看TC边界。 |
| 03 | [空闲接收与 Modbus CRC](06_RS485与ModbusRTU/03_空闲接收与ModbusCRC.md) | UART IDLE不是完整的Modbus帧判定；还要检查地址、功能码、长度、CRC和RTU静默时间。 |

## 协议信号与帧结构参考

[术语对照和一手资料](00_先认识信号总线与数据帧.md)。实际设备的线序、时序、寄存器和载荷含义请继续查对应器件手册。
