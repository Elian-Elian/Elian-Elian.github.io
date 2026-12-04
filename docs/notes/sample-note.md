# 示例笔记：线性代数与控制基础

这是一篇示例学习笔记，方便你预览长文档的阅读体验和右侧大纲自动高亮效果。

## 1. 状态空间方程

连续时间线性定常系统（LTI）通常写作：

$$
\begin{aligned}
\dot{x}(t) &= A x(t) + B u(t) \\
y(t) &= C x(t) + D u(t)
\end{aligned}
$$

### 1.1 稳定性判据

对于自治系统 $\dot{x} = Ax$，系统渐近稳定的充要条件是矩阵 $A$ 的所有特征值均位于复平面左半平面，即：

$$
\operatorname{Re}(\lambda_i(A)) < 0, \quad \forall i = 1, \dots, n
$$

### 1.2 离散化方法

在实际单片机或仿真控制循环中，常用零阶保持（ZOH）或欧拉法进行离散化：

$$
x_{k+1} = (I + A \Delta t) x_k + (B \Delta t) u_k
$$

## 2. 简单仿真代码

```python
import numpy as np

A = np.array([[0.0, 1.0], [-4.0, -1.2]])
B = np.array([[0.0], [1.0]])
dt = 0.01

x = np.array([[1.0], [0.0]])
for step in range(5):
    u = np.array([[0.0]])
    x = x + dt * (A @ x + B @ u)
    print(f"step={step}, x={x.ravel().round(4)}")
```

## 3. 小结与复盘

- 连续模型适合理论推导与极点分析。
- 离散模型适合代码实现，注意采样步长 $\Delta t$ 不能过大，否则会引入数值不稳定。
