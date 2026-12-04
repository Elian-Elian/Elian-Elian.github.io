# STM32 HAL 库函数一页速查手册

本页参考大众化速查手册风格，汇总 STM32（F1 / F4 / G4 / H7 通用）开发中最常用的 **HAL 库函数原型、参数含义与常用回调函数**。需要深入原理、时序和完整例程时，点击各节标题后的链接即可直达详解。

---

## 1. 系统时基与延时

```c
HAL_Delay(uint32_t Delay);      // 毫秒级阻塞延时（依赖 SysTick，不可在同优先级或更高优先级中断中调用）
uint32_t t = HAL_GetTick();     // 获取系统启动以来的毫秒计数（常用于非阻塞定时）
```

> 详解：[时基与数据解析](08-tick-parser.md)

---

## 2. GPIO 与外部中断

```c
// 读写与翻转电平（PinState 取 GPIO_PIN_SET / GPIO_PIN_RESET）
HAL_GPIO_WritePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, GPIO_PinState PinState);
GPIO_PinState state = HAL_GPIO_ReadPin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);
HAL_GPIO_TogglePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);

// 外部中断回调（在任意 .c 文件中重写）
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    if (GPIO_Pin == KEY_Pin) {
        // 按键触发处理
    }
}
```

> 详解：[GPIO 与外部中断](05-gpio-exti.md)

---

## 3. UART 串口

### 阻塞方式（简单调试 / 低频收发）
```c
HAL_UART_Transmit(&huart1, uint8_t *pData, uint16_t Size, uint32_t Timeout);
HAL_UART_Receive(&huart1, uint8_t *pData, uint16_t Size, uint32_t Timeout);
```

### 中断方式（非阻塞，按字节或定长收发）
```c
HAL_UART_Transmit_IT(&huart1, uint8_t *pData, uint16_t Size);
HAL_UART_Receive_IT(&huart1, uint8_t *pData, uint16_t Size);
```

### DMA 方式（高速、大数据量、低 CPU 占用）
```c
HAL_UART_Transmit_DMA(&huart1, uint8_t *pData, uint16_t Size);
HAL_UART_Receive_DMA(&huart1, uint8_t *pData, uint16_t Size);

// 不定长数据接收神器：空闲中断 + DMA（推荐）
HAL_UARTEx_ReceiveToIdle_DMA(&huart1, uint8_t *pData, uint16_t Size);
```

### 常用回调函数
```c
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart);                   // 发送完成
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);                   // 定长接收完成
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size); // 空闲中断/半满/全满接收回调
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart);                    // 帧错误/溢出错误恢复
```

> 详解：[UART 串口](01-uart.md) · [RS485 与 Modbus](04-rs485-modbus.md)

---

## 4. I2C 总线

> 注意：HAL 库的 `DevAddress` 参数需要传入 **左移 1 位后的 8 位地址**（即 `addr7 << 1`）。

### 主机直接收发
```c
// 阻塞方式
HAL_I2C_Master_Transmit(&hi2c1, uint16_t DevAddress, uint8_t *pData, uint16_t Size, uint32_t Timeout);
HAL_I2C_Master_Receive(&hi2c1, uint16_t DevAddress, uint8_t *pData, uint16_t Size, uint32_t Timeout);

// 中断 / DMA 方式
HAL_I2C_Master_Transmit_IT(&hi2c1, DevAddress, pData, Size);
HAL_I2C_Master_Receive_IT(&hi2c1, DevAddress, pData, Size);
HAL_I2C_Master_Transmit_DMA(&hi2c1, DevAddress, pData, Size);
HAL_I2C_Master_Receive_DMA(&hi2c1, DevAddress, pData, Size);
```

### 传感器寄存器读写（最常用）
```c
// MemAddSize 取 I2C_MEMADD_SIZE_8BIT 或 I2C_MEMADD_SIZE_16BIT
HAL_I2C_Mem_Write(&hi2c1, DevAddress, uint16_t MemAddress, uint16_t MemAddSize, uint8_t *pData, uint16_t Size, uint32_t Timeout);
HAL_I2C_Mem_Read(&hi2c1, DevAddress, uint16_t MemAddress, uint16_t MemAddSize, uint8_t *pData, uint16_t Size, uint32_t Timeout);

// 检测从设备是否在线
HAL_I2C_IsDeviceReady(&hi2c1, DevAddress, uint32_t Trials, uint32_t Timeout);
```

> 详解：[I2C 总线](02-i2c.md)

---

## 5. SPI 总线

> 提示：若使用软件片选（推荐），传输前手动拉低 CS 引脚，传输完成后拉高。

```c
// 阻塞方式
HAL_SPI_Transmit(&hspi1, uint8_t *pData, uint16_t Size, uint32_t Timeout);
HAL_SPI_Receive(&hspi1, uint8_t *pData, uint16_t Size, uint32_t Timeout);
HAL_SPI_TransmitReceive(&hspi1, uint8_t *pTxData, uint8_t *pRxData, uint16_t Size, uint32_t Timeout);

// 中断方式
HAL_SPI_Transmit_IT(&hspi1, pData, Size);
HAL_SPI_Receive_IT(&hspi1, pData, Size);
HAL_SPI_TransmitReceive_IT(&hspi1, pTxData, pRxData, Size);

// DMA 方式
HAL_SPI_Transmit_DMA(&hspi1, pData, Size);
HAL_SPI_Receive_DMA(&hspi1, pData, Size);
HAL_SPI_TransmitReceive_DMA(&hspi1, pTxData, pRxData, Size);
```

> 详解：[SPI 总线](03-spi.md)

---

## 6. TIM 定时器、PWM 与编码器

### 基础定时与中断
```c
HAL_TIM_Base_Start(&htim2);
HAL_TIM_Base_Stop(&htim2);
HAL_TIM_Base_Start_IT(&htim2);
HAL_TIM_Base_Stop_IT(&htim2);

// 定时器溢出更新回调
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM2) {
        // 周期任务逻辑
    }
}
```

### PWM 输出
```c
HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);

// 动态修改占空比（比较值 CCR）与周期（ARR）
__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, compareValue);
__HAL_TIM_SET_AUTORELOAD(&htim1, periodValue);
```

### 编码器模式
```c
HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);
int16_t delta = (int16_t)__HAL_TIM_GET_COUNTER(&htim3);
__HAL_TIM_SET_COUNTER(&htim3, 0);
```

> 详解：[TIM 定时器与 PWM](06-tim-pwm.md)

---

## 7. ADC 模数转换

```c
// 单次轮询采样
HAL_ADC_Start(&hadc1);
HAL_ADC_PollForConversion(&hadc1, 10);
uint32_t raw = HAL_ADC_GetValue(&hadc1);
HAL_ADC_Stop(&hadc1);

// 中断 / DMA 连续采样（多通道推荐 DMA + Circular）
HAL_ADC_Start_IT(&hadc1);
HAL_ADC_Start_DMA(&hadc1, uint32_t *pData, uint32_t Length);

// 转换完成回调
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc);
```

> 详解：[ADC 采样](07-adc.md)

---

## 8. CAN 与 FDCAN 总线

### 经典 bxCAN（F1 / F4 系列常见）
```c
HAL_CAN_ConfigFilter(&hcan1, &sFilterConfig);
HAL_CAN_Start(&hcan1);
HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING);
HAL_CAN_AddTxMessage(&hcan1, &txHeader, txData, &txMailbox);
HAL_CAN_GetRxMessage(&hcan1, CAN_RX_FIFO0, &rxHeader, rxData);
```

### FDCAN（G4 / H7 系列常见）
```c
HAL_FDCAN_ConfigFilter(&hfdcan1, &sFilterConfig);
HAL_FDCAN_ConfigGlobalFilter(&hfdcan1, FDCAN_REJECT, FDCAN_REJECT, FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE);
HAL_FDCAN_Start(&hfdcan1);
HAL_FDCAN_ActivateNotification(&hfdcan1, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0);
HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &txHeader, txData);
HAL_FDCAN_GetRxMessage(&hfdcan1, FDCAN_RX_FIFO0, &rxHeader, rxData);
```

> 详解：[CAN 与 FDCAN 专题](../02-can-fdcan/01-can-bxcan.md)
