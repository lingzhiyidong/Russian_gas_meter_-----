# 超声波燃气表固件 · 结构与执行顺序分析

本目录是 `v2.1/` 固件源码的**可视化结构分析文档**，全部基于实际读取得出（源文件为 GBK 编码，分析时已转 UTF-8 镜像）。

| 文件 | 内容 | 建议阅读顺序 |
|---|---|---|
| `01_代码组成结构.md` | 分层架构图、目录树、模块职责表、依赖方向图、编译单元与缺失清单、命名约定 | ① |
| `02_执行顺序.md` | 上电初始化时序、主循环调度器流程、中断→命令位映射、4 个典型业务时序、休眠唤醒状态图、时序风险 | ② |
| `03_数据与存储与通信.md` | 数据流总图、`fst` 字段表、三层状态体系、EEPROM 布局、四路通信链路、校验算法、遗留陷阱 | ③ |

---

## 一句话概括

固件在 **HC32L176KATA (Cortex-M0+)** 上实现一台超声波燃气表：**裸机 + 位标志命令调度器**（无 RTOS），主循环每轮先喂狗，然后按 `rst.enBit.sysComm` 的 14 个命令位串行执行处理函数，**所有命令位清零后立即进入深休眠**，靠中断唤醒。4 路串口分别对接基表超声板、4G 模组、RS485 和上位机；128KB 外部 I2C EEPROM 以「有效标志 + CRC16 + 环形历史区」方式存储参数与记录；LCD 用片内段码控制器直驱玻璃屏。

## 架构速览

```
main.c ──► userSys_Init() ──► while(1){ Wdt_Feed(); NormalMode(); }
                                              │
              ┌───────────────────────────────┴───────────────┐
              │ sys_run.c  位标志命令调度器（14 个 cmd_xxx）   │
              └───┬───────┬───────┬───────┬───────┬───────────┘
              计量      存储     显示     阀门     通信/故障
             umu_ap   eep_server lcd_server valve_server host_pc_* / comm_ht_* / err_server
                  │       │        │        │          │
              ┌───┴───────┴────────┴────────┴──────────┴───┐
              │ HAL：sq_board_har · net_har · host_pc_har   │
              │      RS485_driver · i2c_har · lcd_har       │
              │      time_har · key_har · cap_har · valve_har│
              └────────────────────┬────────────────────────┘
                                   │
              ┌────────────────────┴────────────────────────┐
              │ driver/src/*.c (DDL) + CMSIS + startup + ISR │
              └─────────────────────────────────────────────┘
```

---

## 如何查看图

- **VS Code**：安装扩展 `Markdown Preview Mermaid Support`（或 `Markdown Preview Enhanced`），`Ctrl+Shift+V` 预览即渲染 Mermaid 图。
- **GitHub / GitLab**：直接预览 `.md` 文件即可渲染。
- **纯文本环境**：每张关键图都附有 ASCII 版本或表格替代描述，无需渲染器也能读。

---

## 阅读这份分析时必须知道的前提

1. **这不是一份完整可编译的源码树。** 工程链接了预编译库 `MDK/HC32L17X.lib`，其中 `eep_server_bin.o`、`sys_run_bin.o`、`common_util_bin.o`、`lcd_har_bin.o`、`params_data_bin.o` 提供了源码中**缺失的一部分实现**（如 `cmd_logicJudge`、`checkStatus`、`callbackInit`、`ChkFlowFault`、`MonthHistory_Push`、`txBzw/rxBzw`、`EEPROM_ReadParam`、`split_u64`、AES 等）。另有三份源文件（`comm_ht_server.c`、`err_server.c`、`host_pc_ht_server.c`）只剩头文件。
2. **文档中标注 `※库实现` 的位置是推断**，依据是调用存在、源码无定义、`HC32L17X.map` 中出现对应符号；具体行为需拿到库源码才能确认。
3. 已确认的**待修问题**见 `03_数据与存储与通信.md` 第 3.8 节，其中 `Eeprom_Store()` 的 `switch` 贯穿会导致写错存储区，建议优先处理。

---

*分析基于 2026-07 的 `v2.1` 快照；源码编码 GBK。*
