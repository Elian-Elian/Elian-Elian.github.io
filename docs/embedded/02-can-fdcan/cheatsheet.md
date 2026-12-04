# CAN / FDCAN 常用函数一页速查

本页汇总 STM32 开发中最常用的 **bxCAN（F1 / F4 常见）** 与 **FDCAN（G4 / H7 常见）** HAL 库函数原型、标准配置模板与中断回调函数。需要深入位时序、消息 RAM 与总线原理时，可点击左侧对应章节。

---

## 1. 经典 bxCAN（F1 / F4 系列）

### 初始化、过滤器与启动
```c
// 1. 配置过滤器（示例：接收全部标准帧到 FIFO0）
CAN_FilterTypeDef filter = {0};
filter.FilterBank           = 0;
filter.FilterMode           = CAN_FILTERMODE_IDMASK;
filter.FilterScale          = CAN_FILTERSCALE_32BIT;
filter.FilterIdHigh         = 0x0000;
filter.FilterIdLow          = 0x0000;
filter.FilterMaskIdHigh     = 0x0000;
filter.FilterMaskIdLow      = 0x0000;
filter.FilterFIFOAssignment = CAN_RX_FIFO0;
filter.FilterActivation     = ENABLE;
HAL_CAN_ConfigFilter(&hcan1, &filter);

// 2. 启动 CAN 并开启接收中断
HAL_CAN_Start(&hcan1);
HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING);
```

### 发送与接收
```c
// 发送一帧标准数据帧
CAN_TxHeaderTypeDef txHeader = {0};
txHeader.StdId = 0x200;
txHeader.IDE   = CAN_ID_STD;
txHeader.RTR   = CAN_RTR_DATA;
txHeader.DLC   = 8;
uint32_t txMailbox = 0;
HAL_CAN_AddTxMessage(&hcan1, &txHeader, txData, &txMailbox);

// 在接收回调中读取一帧
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan) {
    CAN_RxHeaderTypeDef rxHeader;
    uint8_t rxData[8];
    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rxHeader, rxData) == HAL_OK) {
        // 按 rxHeader.StdId 分发解析
    }
}
```

---

## 2. FDCAN（G4 / H7 系列）

### 初始化、过滤器与启动
```c
// 1. 配置标准 ID 过滤器（示例：全部通过进入 FIFO0）
FDCAN_FilterTypeDef filter = {0};
filter.IdType       = FDCAN_STANDARD_ID;
filter.FilterIndex  = 0;
filter.FilterType   = FDCAN_FILTER_MASK;
filter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
filter.FilterID1    = 0x000;
filter.FilterID2    = 0x000;
HAL_FDCAN_ConfigFilter(&hfdcan1, &filter);

// 2. 配置全局过滤策略（未匹配帧拒绝）
HAL_FDCAN_ConfigGlobalFilter(&hfdcan1,
    FDCAN_REJECT, FDCAN_REJECT,
    FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE);

// 3. 启动 FDCAN 并开启 FIFO0 新报文中断
HAL_FDCAN_Start(&hfdcan1);
HAL_FDCAN_ActivateNotification(&hfdcan1, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0);
```

### 发送一帧经典 CAN 报文（通过 FDCAN 外设）
```c
FDCAN_TxHeaderTypeDef txHeader = {0};
txHeader.Identifier          = 0x200;
txHeader.IdType              = FDCAN_STANDARD_ID;
txHeader.TxFrameType         = FDCAN_DATA_FRAME;
txHeader.DataLength          = FDCAN_DLC_BYTES_8;
txHeader.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
txHeader.BitRateSwitch       = FDCAN_BRS_OFF;
txHeader.FDFormat            = FDCAN_CLASSIC_CAN;
txHeader.TxEventFifoControl  = FDCAN_NO_TX_EVENTS;
txHeader.MessageMarker       = 0;

HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &txHeader, txData);
```

### 接收中断回调与错误恢复
```c
// FIFO0 收到新报文回调
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs) {
    if ((RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) != 0) {
        FDCAN_RxHeaderTypeDef rxHeader;
        uint8_t rxData[8];
        if (HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &rxHeader, rxData) == HAL_OK) {
            // 按 rxHeader.Identifier 解析
        }
    }
}

// Bus-Off 离线恢复（需开启 FDCAN_IT_BUS_OFF 中断通知）
void HAL_FDCAN_ErrorStatusCallback(FDCAN_HandleTypeDef *hfdcan, uint32_t ErrorStatusITs) {
    if ((ErrorStatusITs & FDCAN_IT_BUS_OFF) != 0) {
        HAL_FDCAN_Stop(hfdcan);
        HAL_FDCAN_Start(hfdcan);
    }
}
```

---

## 3. 常见排查速查表

| 现象 | 最高频原因 | 排查要点 |
| :--- | :--- | :--- |
| 发不出去 / 报 ACK 错误 | 总线只有 1 个节点，或没接 120Ω 终端电阻 | 确认至少两个正常节点在线、CANH/CANL 未接反、波特率一致 |
| 能发但收不到中断 | 没调用 `ActivateNotification` 或过滤器拒收 | 检查 NVIC 中断是否勾上、过滤器配置是否指向 FIFO0 |
| 发送几帧后卡死 | 发送邮箱/队列满，对端未应答导致重传 | 检查 `HAL_FDCAN_GetTxFifoFreeLevel()` 与物理层接线 |
| 偶尔掉线后彻底瘫痪 | 触发 Bus-Off 后未恢复 | 开启 `FDCAN_IT_BUS_OFF` 回调恢复，并排查电源地与干扰 |
