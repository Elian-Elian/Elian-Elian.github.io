# 08 定时器 TIM、PWM 与编码器

## 学习目标与使用场景

读取编码器计数增量并控制PWM，理解CCR、ARR和采样回绕。

## 信号简介：定时器、PWM 与编码器

TIM 是计数与定时外设，既能产生周期事件，也能输出 PWM、捕获边沿或计数编码器脉冲；它没有统一的通信帧。

| 类型 | 外部信号与数据含义 |
| --- | --- |
| 基本定时 | 可完全在芯片内计时，不需要外部信号线。 |
| PWM | 常见一根单端输出线和参考地；由周期、占空比、极性表达控制量。 |
| 输入捕获 | 记录边沿到来时的计数值，用于计算周期、频率或高电平宽度。 |
| 增量编码器 | A/B 两相通常相差约 90°，相位关系决定方向，边沿用于计数；Z 相可提供每转参考。 |

编码器 A/B 是两个不同的相位信号，并不是一对差分信号；差分编码器可能另外提供 A+/A−、B+/B−，需对应接收电路。PWM 的“一根信号线”也不意味着它是 1-Wire 总线。

## 一个周期与一组计数是什么

对于内部时钟、向上计数、边沿对齐、PWM1 高有效且配置无其他分频影响的例子：计数频率 fCNT=fTIM/(PSC+1)，PWM 频率 fPWM=fCNT/(ARR+1)，占空比约 CCR/(ARR+1)。中心对齐、极性反转等配置需要另算。fTIM 要从真实时钟树确认，不能直接使用 CPU 主频。

假设 fTIM=100MHz、PSC=99、ARR=999，则 fCNT=1MHz、周期 1ms；CCR=250 表示约 250μs 高电平，即 25%。它没有帧头和 CRC。某些舵机用高电平脉宽表达位置，但脉宽范围、周期和角度对应关系由设备规定。

若捕获同极性边沿计数从 1000 到 2500，且已正确处理回绕、fCNT=1MHz，则周期 1500μs、频率约 666.7Hz。编码器从 1000 到 1012 表示增加 12 个计数，不自动等于 12°；还需每转计数、倍频和减速比。IT/DMA 用于报告或搬运计数，不能自动给计数附加物理单位。

## 常用函数：函数、参数与作用

### 1. `HAL_TIM_Base_Start(htim)` / `HAL_TIM_Base_Stop(htim)`

**参数：**定时器句柄。

**作用：**启动或停止基本计数，不开启更新中断。

### 2. `HAL_TIM_Base_Start_IT(htim)` / `HAL_TIM_Base_Stop_IT(htim)`

**参数：**定时器句柄。

**作用：**启动或停止带更新中断的计数。

### 3. `HAL_TIM_PeriodElapsedCallback(htim)`

**参数：**产生更新事件的定时器句柄。

**作用：**处理周期更新中断，先检查实例，避免多个定时器串用。

### 4. `HAL_TIM_PWM_Start(htim, channel)` / `HAL_TIM_PWM_Stop(htim, channel)`

**参数：**句柄、`TIM_CHANNEL_1` 等通道常量。

**作用：**开启或停止 PWM 输出。

### 5. `__HAL_TIM_SET_COMPARE(htim, channel, compare)`

**参数：**句柄、通道、CCR 比较值。

**作用：**修改比较值以调整占空比，不是直接填写百分数。

### 6. `__HAL_TIM_GET_COUNTER(htim)` / `__HAL_TIM_SET_COUNTER(htim, count)`

**参数：**句柄；写入时另传计数值。

**作用：**读取或设置 CNT，常用于计时和编码器读数。

### 7. `__HAL_TIM_GET_AUTORELOAD(htim)` / `__HAL_TIM_SET_AUTORELOAD(htim, arr)`

**参数：**句柄；写入时另传 ARR 值。

**作用：**读取或调整自动重装载值。存在预装载时，新值何时生效要看更新事件。

### 8. `HAL_TIM_IC_Start_IT(htim, channel)` / `HAL_TIM_ReadCapturedValue(htim, channel)`

**参数：**句柄、输入捕获通道。

**作用：**启动中断捕获或读取捕获计数；回调为 `HAL_TIM_IC_CaptureCallback(htim)`。

### 9. `HAL_TIM_Encoder_Start(htim, channels)` / `HAL_TIM_Encoder_Stop(htim, channels)`

**参数：**句柄、通道组合，常见为 `TIM_CHANNEL_ALL`。

**作用：**启动或停止硬件编码器模式；需先配置 TI1/TI2、计数范围和输入滤波。

## 简单示例：将编码器增量转换成 PWM 占空比

### 配置步骤

1. 使用两个独立定时器：一个16位编码器模式，ARR=65535；一个向上计数、边沿对齐PWM1高有效输出，ARR=999。
2. 按实际引脚配置编码器输入及PWM复用，不连接电机功率级做初次实验。
3. 分别启动编码器与PWM并检查返回值，再按固定周期调用示例。

### 信号配置与示例代码

演示采用两个不同的定时器：一个 16 位编码器定时器，ARR=65535；一个边沿对齐、向上计数、PWM1 高有效定时器，ARR=999。初始化和启动都成功后，按固定周期在前台调用下面函数；只演示信号，不连接电机功率级。

```c
#include "tim.h"

/* 首次调用仅记住初值；一个实例使用一组静态状态。 */
void TIM_Demo_Poll(TIM_HandleTypeDef *encoder, TIM_HandleTypeDef *pwm)
{
    static uint16_t previous;
    static uint8_t initialized = 0;
    uint16_t current = (uint16_t)__HAL_TIM_GET_COUNTER(encoder);
    if (!initialized) { previous = current; initialized = 1; return; }

    uint16_t raw_delta = (uint16_t)(current - previous);
    int32_t delta = (raw_delta <= 32767U) ? (int32_t)raw_delta : (int32_t)raw_delta - 65536;
    previous = current;
    uint32_t magnitude = (uint32_t)((delta < 0) ? -delta : delta);
    if (magnitude > 999) { magnitude = 999; }
    __HAL_TIM_SET_COMPARE(pwm, TIM_CHANNEL_1, magnitude);
}
```

**解析：**周期增量为 500 时，CCR=500，在上述 PWM 配置下约为 50%。增量处理要求单次采样位移绝对值小于 32768 个计数，否则会产生方向歧义。若求转速，还要根据实际编码器分辨率、倍频、减速比和采样周期换算。

> **工程实践建议**：定时器中断里只做轻量操作（如更新计数器、置位标志或触发高频控制节拍），避免在中断里执行耗时计算或串口打印；低频周期任务（如 10ms / 100ms 状态刷新）可以用 `HAL_GetTick()` 非阻塞轮询或交由 RTOS 任务调度。

### 执行过程

首次记住编码器初值 → 读取当前计数 → 处理16位回绕增量 → 取幅值并限幅 → 更新CCR。

### 预期现象与验证边界

编码器增量幅值变化时，PWM比较值随之变化；可用调试器观察CNT与CCR，或用示波器测量输出。

上述为代码推导的预期，未作物理板验证。代码仍为独立教学片段，未加入机器人固件目标。

## 常见错误

- 直接把百分数写入CCR：需结合ARR换算。
- 任意长间隔读取后强行推断方向：采样增量超过半量程会有歧义。
- 拿两个不同时间读取的计数相减却不记录周期：不能准确换算转速。

## 练习与参考答案

**问题：**ARR=999、CCR=250时，本例PWM占空比约多少？

**答案：**在指定PWM模式下约250/(999+1)=25%。其他极性、模式或计数方式要分别分析。

---

## 本章分支

| 顺序 | 分支 | 重点 |
|---|---|---|
| 01 | [基本定时与 IT](08_TIM定时器与PWM/01_基本定时IT.md) | 中断频率由时钟、PSC和ARR共同决定。 |
| 02 | [PWM 输出](08_TIM定时器与PWM/02_PWM.md) | CCR不是百分数，需结合ARR和计数模式换算。 |
| 03 | [输入捕获](08_TIM定时器与PWM/03_输入捕获.md) | 捕获值是计数值，需要按定时器频率换算时间。 |
| 04 | [编码器模式](08_TIM定时器与PWM/04_编码器.md) | 读取增量时要处理回绕；采样间隔过大会产生方向歧义。 |

## 协议信号与帧结构参考

[术语对照和一手资料](00_先认识信号总线与数据帧.md)。实际设备的线序、时序、寄存器和载荷含义请继续查对应器件手册。
