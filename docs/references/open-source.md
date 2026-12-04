# 开源参考工程索引

为了保持文档站轻量与快速部署，大型 STM32 开源代码仓库与压缩包保留在本地硬盘（`D:\27Robocon\reference`）或各自的 GitHub 仓库中，**本页只记录架构要点、目录拆解与参考价值**。

## 已收集的参考工程

| 工程名称 | 硬件 / 平台 | 核心参考亮点 | 本地路径 |
| :--- | :--- | :--- | :--- |
| **华南理工 RC2026 R1 (`RC2026_R1-Ver2_main_final`)** | STM32H7 (`H7_STD`) | 包含完整的 `软件框架图.drawio`、`状态机设计.drawio` 与 `硬件列表.xlsx`，适合学习大型赛队工程顶层架构 | `D:\27Robocon\reference\RC2026_R1-Ver2_main_final(华南理工)` |
| **华南理工 26R2 (`26R2V2-main`)** | STM32 | 按版本迭代（`V2.1` → `V2.1.1` → `V2.2` → `V2.3`）组织，适合观察工程重构与演进过程 | `D:\27Robocon\reference\26R2V2-main（华南理工）` |
| **达妙 MC02 BSP (`damiao_mc02_bsp-main`)** | 达妙 MC02 开发板 | 官方/社区板级支持包与测试例程，附带 `开发日志.md` 与 `readme.md`，适合查板载外设与驱动细节 | `D:\27Robocon\reference\damiao_mc02_bsp-main` |
| **R2 Overcomer (`38 - R2_Overcomer`)** | STM32 (MDK-ARM / SRML) | 经典的 `SRML` + `Robot` + `TASK` 分层写法，适合对比学习底层库封装风格 | `D:\27Robocon\reference\38 - R2_Overcomer -  satrt_3 7.14` |

## 如何使用本页

1. **做架构设计前**：优先查阅华南理工 R1 的状态机与软件框架图，理清模块边界。
2. **调具体硬件前**：优先翻阅达妙 MC02 BSP 与自己 `HAL / CAN` 教程对照引脚和时钟配置。
3. **持续补充**：每拆解完一个开源工程的某个模块（例如 CAN 队列封装、底盘解算或状态机），都可以在本板块新建一篇专题拆解笔记。
