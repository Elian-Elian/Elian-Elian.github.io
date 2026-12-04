# PID 公式、代码模板与调参一页速查

本页提供一套**不依赖任何特定工程**的通用离散 PID 公式、极简 C 语言模板以及工程调参口诀，适用于 STM32 电机速度环、位置环、云台角度环与温控等常见闭环场景。

---

## 1. 两种最常用离散 PID 公式

设采样周期为 $T$，当前误差 $e_k = r_k - y_k$（目标值 $-$ 反馈值）：

### 位置式 PID（最常用：速度环 / 位置环）
$$
u_k = K_p e_k + K_i \sum_{j=0}^{k} e_j + K_d (e_k - e_{k-1})
$$

### 增量式 PID（适合步进/舵机增量输出、防积分突变）
$$
\Delta u_k = K_p (e_k - e_{k-1}) + K_i e_k + K_d (e_k - 2e_{k-1} + e_{k-2})
$$
$$
u_k = u_{k-1} + \Delta u_k
$$

---

## 2. 通用极简 C 语言位置式 PID 模板（带积分限幅与输出限幅）

可直接复制到任意 STM32 C / C++ 工程中使用：

```c
typedef struct {
    float kp, ki, kd;
    float i_max;        // 积分项限幅
    float out_max;      // 总输出限幅
    float integral;
    float prev_err;
} PID_t;

static float clampf(float val, float limit) {
    if (val > limit)  return limit;
    if (val < -limit) return -limit;
    return val;
}

float PID_Update(PID_t *pid, float target, float feedback) {
    float err = target - feedback;

    // 1. 比例项
    float p_out = pid->kp * err;

    // 2. 积分项 + 抗积分饱和限幅
    pid->integral += pid->ki * err;
    pid->integral = clampf(pid->integral, pid->i_max);

    // 3. 微分项
    float d_out = pid->kd * (err - pid->prev_err);
    pid->prev_err = err;

    // 4. 总输出限幅
    return clampf(p_out + pid->integral + d_out, pid->out_max);
}
```

---

## 3. 工程常用改进项速查

| 改进技术 | 解决什么痛点 | 核心做法 |
| :--- | :--- | :--- |
| **积分限幅 / 抗饱和** | 电机堵转或大阶跃后严重超调 | 限制积分累加最大值，或输出饱和时停止同向积分 |
| **积分分离** | 误差很大时积分过早累积导致剧烈震荡 | 仅当 $|e_k| < \text{threshold}$ 时才启用积分项 |
| **变速积分** | 兼顾快速响应与平滑收敛 | 误差越大积分权重越小，线性衰减到 0 |
| **微分先行 / 不完全微分** | 目标值突变产生微分冲击，或编码器噪声放大 | 对反馈量而非误差求微分，并对微分项加一阶低通滤波 |
| **前馈控制（Feedforward）** | 纯反馈响应滞后、重力/摩擦造成稳态偏差 | 输出叠加 $u_{\text{ff}}$（如重力补偿或速度前馈） |

---

## 4. 经典调参顺序与口诀

### 单环调参（以电机速度环为例）
1. **先确认符号与周期**：给一个很小的 $K_p$，确认反馈方向正确（正误差产生正向加速，别接成正反馈飞车！）。
2. **调 $K_p$（比例）**：$K_i = K_d = 0$，从小到大加 $K_p$，直到系统响应迅速且出现轻微超调/震荡，回退约 20%~30%。
3. **调 $K_i$（积分）**：慢慢加大 $K_i$ 消除稳态误差；若出现低频大幅来回晃动，说明 $K_i$ 过大或积分限幅太宽。
4. **调 $K_d$（微分）**：速度环一般可以不加或加很小；位置环加 $K_d$ 抑制超调与过冲，若电机发出高频啸叫说明 $K_d$ 过大。

### 串级双环（位置外环 + 速度内环）
> **铁律：先调内环，再调外环！**
1. 断开位置环，把**速度内环**调到响应快、无明显震荡。
2. 接上**位置外环**（其输出限幅即为最大允许转速），通常外环只用 `P` 或 `PD` 即可获得非常干净的定位效果。
