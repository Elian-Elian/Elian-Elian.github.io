# 00 先认识信号、总线与数据帧

## 先回答“这是什么信号”

描述一个接口时，可以依次问：用什么电平或电压差表示数据、几根信号线、谁提供时钟、谁能发送、怎样确认一段数据的边界。下面这些分类各回答不同问题，可以同时使用。

| 名词 | 它回答的问题 | 例子 |
| --- | --- | --- |
| 数字 / 模拟 | 信息用离散状态还是连续量表达？ | UART 是数字信号；ADC 输入通常是模拟电压。 |
| 单端 / 差分 | 接收器看一根线相对参考的电压，还是两根线的电压差？ | MCU UART 引脚通常单端；CAN_H/L、RS485 A/B 是差分线对。 |
| 串行 / 并行 | 数据按时间逐位发送，还是多个位同时占多根线？ | 本教程通信总线均为串行。 |
| 同步 / 异步 | 是否使用显式时钟线协调传输？ | I²C/SPI 有时钟线；UART 无独立时钟线。CAN 无独立时钟线，但需要按总线边沿进行位同步。 |
| 单工 / 半双工 / 全双工 | 只能单向、双向轮流，还是双向同时？ | 普通 TX/RX UART 可全双工；二线 RS485 通常半双工。 |
| 点对点 / 共享总线 | 一条连接只连两个设备，还是多个节点共用？ | 普通 UART 常点对点；I²C、CAN 可多节点共享。 |

“单端”不等于“单线”，“两根线”不等于“全双工”。描述线数时通常只数信号线，电源、地、屏蔽和方向使能另列。实际接线仍须看原理图和器件手册。

## 什么叫单总线

工程中“单总线”常指一根双向数据线配合参考地，通过约定时序完成通信。1-Wire 是有具体复位、应答、时隙和寻址规则的一类接口；并非所有只用一根信号线的接口都是 1-Wire。

例如 PWM 常只用一根输出线，但用周期和脉宽表达量；只连接 UART TX 的调试输出也是一根信号线，但仍是 UART 字符格式。STM32 UART 单线半双工还需要专门配置和电路。应写明接口名称、信号和传输规则，避免只写“单总线”。

## 各章接口对照

| 接口 | 常见信号和传输方式 | 数据边界或基本单位 |
| --- | --- | --- |
| UART | TX、RX；单端、异步、点对点、可全双工。 | 字符有起始/数据/可选校验/停止位；业务报文另定。 |
| I²C | SDA、SCL；单端、开漏上拉、同步、共享总线。 | START、地址/方向、逐字节 ACK、STOP；可重复 START。 |
| SPI | SCK、MOSI、MISO、CS；常见单端、同步、全双工。 | 时钟移动数据；命令/地址/占位/数据和片选规则看器件。 |
| CAN / bxCAN | CAN_H、CAN_L；差分、共享总线、仲裁。 | 标准或扩展 ID、DLC、0～8 字节数据及硬件校验等。 |
| FDCAN | 同样使用 CAN 总线；外设可配置经典或 FD。 | FD 可到 64 字节，支持可选 BRS；扩展 ID 不代表 FD。 |
| RS485 | 常用 A、B 差分双线半双工，也有四线方式。 | 电气层本身不规定报文；可承载 UART 字符和 Modbus RTU。 |
| GPIO / EXTI | 电平输入输出、边沿事件。 | 没有统一数据帧；有效电平和消抖由实际电路决定。 |
| TIM / PWM | 定时、脉冲、编码器等。 | 周期、脉宽、计数；单位需要时钟和设备参数换算。 |
| ADC | 单端或差分模拟输入。 | 每次转换产生样本；DMA 数组顺序由扫描配置决定。 |

SPI 和 I²C 的其他工作模式、CAN 物理层类型及特例要看对应章节和实际器件，上表列的是本教程的常见情形。

## bit、字节、帧、事务、报文分别是什么

bit 是一个二进制位；本教程一个字节为 8 bit。帧通常指某层传输的完整单位，但必须说明是哪一层。

以 UART 8N1 为例，发送数值 0xAA 这个字节会在线上占 10 bit：起始位、8 个数据位、停止位。若应用定义 AA 01 2C D7 55 为完整报文，则一个应用报文包含五个 UART 字符帧。HAL 接收数组中只有五个数据字节，起止位由硬件处理。

I²C 更常用“事务”描述一次从 START 到 STOP 的访问。SPI 常用“传输”或“命令事务”，边界依器件的片选和命令规则。CAN 帧有控制器识别的完整边界，软件接收头部和载荷。Modbus RTU 是 UART 字符之上的报文，需检查静默间隔、地址、功能码和 CRC。

“收到 8 个字节”并不自动说明收到完整业务报文，还需知道该层的边界约定。CAN 大业务报文也可能跨多个 CAN 帧传输。

## IT 和 DMA 位于哪一层

阻塞方式由 CPU 等待传输；IT 用中断推动处理；DMA 在外设与内存间搬运数据。它们改变处理方式，不改变 UART 起止位、I²C ACK 或 SPI 时钟模式等线上的规则。

回调意味着某个配置条件或缓冲区边界发生，不必然意味着设备的一条完整业务报文到齐。尤其 UART IDLE、DMA 半满/全满都要结合累计长度与解析状态处理。异步启动成功也不等于最后一个比特已离开引脚。

## 看设备协议手册的顺序

1. 查接口电压、引脚方向、收发器、参考地和接线。
2. 查时钟/波特率、位序、数据位、校验与停止位、工作模式。
3. 查事务或报文边界、地址、命令、长度和校验覆盖范围。
4. 查数值大小端、符号、单位、比例、偏移和允许范围。
5. 查发送周期、响应超时、异常码和重试规则。
6. 最后选择对应 HAL 函数和阻塞/IT/DMA 模式，并验证返回值和接收结果。

先读各章简介，再按“函数—参数—作用 → 简单收发与解析示例”学习。教学地址和帧格式用于解释规则，真实设备必须按其手册和工程配置实现。

## 一手资料

- [NXP I²C 总线规范 UM10204](https://www.nxp.com/docs/en/user-guide/UM10204.pdf)。
- [ST SPI 使用提示 AN5543](https://www.st.com/resource/en/application_note/an5543-guidelines-for-enhanced-spi-communication-on-stm32-mcus-and-mpus-stmicroelectronics.pdf)。
- [ST FDCAN 简介 AN5348](https://www.st.com/resource/en/application_note/an5348-introduction-to-fdcan-peripherals-for-stm32-mcus-stmicroelectronics.pdf)。
- [Modbus 串行规范 V1.02](https://www.modbus.org/docs/Modbus_over_serial_line_V1_02.pdf)。
- [TI RS485 设计指南](https://www.ti.com/lit/an/slla272d/slla272d.pdf)。
- [ST GPIO 配置 AN4899](https://www.st.com/resource/en/application_note/DM00315319-.pdf)、[TIM 应用示例 AN4776](https://www.st.com/en/embedded-software/x-cube-timcooker.html)、[ADC 精度 AN2834](https://www.st.com/resource/en/application_note/an2834-how-to-get-the-best-adc-accuracy-in-stm32-microcontrollers-stmicroelectronics.pdf)。
