# Markdown 与公式示例

本页展示了 ElianNotes 支持的常用写作语法。

## 1. 文本与引用

> 提示：你可以在正文中自由使用 **粗体**、*斜体*、`行内代码` 以及 [内部文档链接](../intro.md)。

## 2. 数学公式（KaTeX）

行内公式示例：状态方程为 $\dot{x} = Ax + Bu$，其中 $x \in \mathbb{R}^n$。

块级公式示例：

$$
J = \int_{0}^{\infty} \left( x^\top Q x + u^\top R u \right) dt
$$

## 3. 代码块与一键复制

```python
import numpy as np

def pd_controller(q_des, q, dq_des, dq, kp=20.0, kd=1.5):
    return kp * (q_des - q) + kd * (dq_des - dq)

tau = pd_controller(1.0, 0.4, 0.0, 0.1)
print(f"torque = {tau:.2f}")
```

## 4. 表格

| 功能 | 状态 | 说明 |
| :--- | :---: | :--- |
| Markdown 渲染 | ✅ | 使用 `marked.js` |
| 数学公式 | ✅ | 使用 `KaTeX` |
| 代码高亮 & 复制 | ✅ | 使用 `highlight.js` |
| 全文搜索 | ✅ | 按 `Ctrl + K` 快速聚焦搜索框 |
| 暗黑模式 | ✅ | 点击右上角 `◐` 切换并自动记忆 |
