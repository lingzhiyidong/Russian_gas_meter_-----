# `eep_server_bin.c` 复原记录（**22/22 完成**）

最终成绩：**22/22 个函数全部落码，LCS 1504/1711 = 87.9%**（`armclang 6.19 -O1` vs 库的 6.24）。
逐函数数字与全部实测结论见 `agent_anlyze\README.md` 第九节；本文件保留"下一个人接手时
最快的上手路径 + 本轮踩过的坑"。

```powershell
# 一条命令：解库成员 + 编译 + LCS 比对
.\agent_anlyze\tools\build_verify.ps1 -Member eep_server_bin
.\agent_anlyze\tools\build_verify.ps1 -Member eep_server_bin -Section .text.fram_TX_hour -Diff

# 查某个函数的声明行 / 形参 / 局部变量类型 / 所有 struct 成员偏移
.\agent_anlyze\tools\dwarf_vars.ps1 -Dwarf agent_anlyze\raw\eep_server_bin.dwarf.txt -Func saveEvent
.\agent_anlyze\tools\dwarf_vars.ps1 -Dwarf agent_anlyze\raw\eep_server_bin.dwarf.txt -Types
```

## 一、两个决定成败的发现

### 1. `LOG_HOUT_LEN = 16`（原 header 已丢失，反解值）

`v2.1\example\server\eep_server.h` 的 `IDX_*_ADDR` / `ADDR_*` 宏引用了 `LOG_HOUT_LEN`，
但**全仓库没有任何地方定义它**，直接引用会编译失败。
反解：`ADDR_MONTH_DAY = 56665 + 4L = 0xDD99 ⇒ L = 16`，另有两条互证
（`hf_idx` 64B = 4×16、`fram_Idx_RX` 索引地址表步长 16）。
`src\eep_server_bin.c` 顶部已 `#define LOG_HOUT_LEN 16`。

### 2. ★★ 访问 `hf_idx` 与 `fst` 的结构体必须是 **packed**

库里对这两个对象**全部是逐字节 LDRB/STRB**（例如 `fram_find_end_addr` 里
`ldrb +8/+9/+10/+11` 拼 `new_addr`）。只有对齐 1 的 packed 成员才生成这种代码；
一开始写成普通 struct / `*(uint64_t *)` 时整段对不上。

加上 packed 后一次性提分（对象总量 79.9% → 87.9%）：

| 函数 | packed 前 | packed 后 |
|---|---:|---:|
| `fram_find_end_addr` | 83.3% | **93.4%** |
| `fram_FindAddrByTime` | 88.9% | **98.5%** |
| `fram_RX_by_count` | 76.3% | **89.2%** |
| `fram_TX_hour` | 60.4% | **68.7%** |

`fst` 的完整定义在 `HC32L196_WZ_data.h` / `umu_data.h`，但这两个头自己就写着
"与 `params_data.h` 的 MeterModel_e / DEVICE_ID_LEN 重复定义冲突、不要一起 include"，
所以复原文件里按 packed 视图只声明用到的偏移：`v0(+0 u64) / v8(+8 u32) /
v12(+12 u64) / v20(+20 u32) / v26(+26 u16) / v28(+28 u16) / v34(+34 u16)`。

## 二、地址表与常量（编译期探针实测）

```
IDX_HOUR_ADDR   0x1C7    IDX_DAY_ADDR    0x1D7
IDX_MONTH_ADDR  0x1E7    IDX_EVENT_ADDR  0x1F7
ADDR_HIST_HOUR  0x207    ADDR_HIST_HOUR_END  0xCC9F   (容量 2161)
ADDR_HIST_DAY   0xCCA0   ADDR_HIST_DAY_END   0xDD98   (容量 181)
ADDR_MONTH_DAY  0xDD99   ADDR_MONTH_DAY_END  0xF581   (容量 255)
ADDR_EVENT_MONTH 0xF582  ADDR_EVENT_MONTH_END 0xFDB6  (容量 300, 每条 7B)
MOD_PARAM_END   0x1C6    MOD_UPLOAD_FREE  0x1AA  MOD_VALVE_CTRL 0x1BE
MOD_YEAR_MONTE_HIST 0xFE MOD_CRC_ADDR 0x36     MOD_CRC_ADDR_BZ 0x34
LOG_DAILY_LEN=24  EVENTERR_LEN=7  YEAR_MONTH_HIST_LEN=84  NET_UPLOAD_FREE_LEN=20
```

全局量：`hf_idx[4]`（16B×4：[0]时 [1]日 [2]月 [3]事件）、`crcBz = 0x6825`（static）、
`errDataJs`（static u8，源 351）、`upLoad_f`（20B）、`monthHistoryMar`（84B）、
`EventErr`（12B union：`erd{eventCode+0/time+4/crc16+8}` 与 `erdData[12]`）。

## 三、4 个不在 .text 里的 static 内联助手（已在源码里）

```c
static void     get_hist_range(uint8_t js, uint32_t *baseAddr, uint32_t *endAddr);  /* 323 */
static uint16_t hist_capacity (uint32_t baseAddr, uint16_t endAddr);                /* 281 */
static uint16_t get_oldest_k  (uint32_t newAddr, uint32_t baseAddr,
                               uint16_t capacity, uint16_t count);                  /* 295 */
static uint32_t logic_idx_to_addr(uint16_t idx, uint16_t oldestK,
                                  uint32_t baseAddr, uint16_t capacity);            /* 313 */
```

`js=0` → 时区、`js=1` → 日区（`fram_TX_hour` 里还多一个 `js=2` → 月区）。

## 四、还剩的提分空间（不影响交付）

| 函数 | 现状 | 原因 |
|---|---:|---|
| `fram_TX_hour` | 68.7%（295 vs 364）| 6.24 把 count==0 / !=0 两条路径各自完整展开一遍；复原因抽公共段而偏短。纯写法差异 |
| `fram_Idx_RX` | 72.7%（66 vs 58）| 两个 `const uint32_t[4]` 表的地址搬运方式不同 |
| `readFreezeData` | 79.3%（25 vs 29）| 6.24 先把夹紧值算成 `max(a,START)` 再判是否变化才写回 |
| `read_saveEvent` | 82.3%（56 vs 62）| CRC 校验段与 time 数组的寄存器分配不同 |

这 4 个都**语义已确认等价**，差异属编译器版本行为；要再提分只能刻意复制代码路径。

## 五、坑

> ⚠ **① 别用 `Set-Content` / `Get-Content -Raw` 改这些 `.c` / `.md`** —— PS 5.1 按 ANSI 读
> UTF-8，中文注释整片乱码、`*/` 被吃掉导致编译崩。改动一律走编辑器工具。
> ⚠ **② `.ps1` 里别写中文** —— 无 BOM 的 UTF-8 让 PS 5.1 解析失败（`param(...)` 直接报错）。
> ⚠ **③ 注释里别出现 `*/`**（比如写 `IDX_*/ADDR_*`）——会把块注释提前闭合。
