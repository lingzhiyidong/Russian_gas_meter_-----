# 预编译库源码复原工程（agent_anlyze）

## 一、这是什么

本目录用于**从 `HC32L17X.lib` 复原 8 个"源码不可见"的目标文件**的 C 源码。

工程里参与最终固件的 8 个库成员，源码不在仓库（原编译机 `D:\vs\Lbs_Jj\fdw_bin\` 已不存在）：

| # | 库成员 | 原源文件名 | 链接的函数 | 代码字节 | 状态 |
|---|---|---|---:|---:|---|
| 1 | `params_data_bin.o` | `../bin\params_data_bin.c` | 1 | 200 | ✅ **已完成** |
| 2 | `lcd_har_bin.o` | `../bin\lcd_har_bin.c` | 0（已被 `lcd_har.c` 取代） | 24 | ✅ **已完成** |
| 3 | `eep_server_bin.o` | `../bin\eep_server_bin.c` | 15 | 1,872 | ✅ **已完成**（22/22，87.9%）|
| 4 | `sys_run_bin.o` | `../bin\sys_run_bin.c` | 8 | 2,212 | ⏳ 待做 |
| 5 | `common_util_bin.o` | `../bin\common_util_bin.c` | 9 | 2,380 | ⏳ 待做 |
| 6 | `err_server.o` | `../server\err_server.c` | 6 | 2,570 | ⏳ 待做 |
| 7 | `host_pc_ht_server.o` | `../server\host_pc_ht_server.c` | 23 | 5,574 | ⏳ 待做 |
| 8 | `comm_ht_server.o` | `../server\comm_ht_server.c` | 45 | 6,828 | ⏳ 待做 |
| | **合计** | | **107** | **21,636** | |

## 二、为什么可行（关键前提）

这个库是**带完整 DWARF 调试信息**编译的（armclang 6.24，C99，`Prefer Speed` = ≈`-O1`，枚举 small，wchar 2 字节）。

因此可以白拿到：

| 信息 | 来源 |
|---|---|
| 原始源文件名 / 原始编译目录 | `DW_AT_name` / `DW_AT_comp_dir` |
| **每条指令对应源码第几行** | `.debug_line` → `objdump -d -l` |
| 函数名 / 起止地址 / 大小 | `.text.函数名` 段名 + 符号表 |
| **局部变量名 + 类型 + 存储位置** | `DW_TAG_variable` + `DW_AT_location` |
| **参数名 + 类型** | `DW_TAG_formal_parameter` |
| **完整结构体/枚举/位域定义**（含 `bit_size` / `data_bit_offset`） | `DW_TAG_structure_type` / `DW_TAG_union_type` |
| 变量/函数的**声明行号** | `DW_AT_decl_line` |
| 全局变量名（全部符号化） | 链接后 map + 符号表 |
| 字符串常量 | `.rodata` |

**拿不到的**：注释、库内部私有宏名、原始格式/空行、原始表达式写法（`-O1` 会做等价变换）。

## 三、复原方法（标准流程）

```powershell
$AR='C:\Keil_v5\ARM\ARMCLANG\bin\armar.exe'
$OD='C:\Users\Admin\.eide\tools\gcc_arm\bin\arm-none-eabi-objdump.exe'
$RE='C:\Users\Admin\.eide\tools\gcc_arm\bin\arm-none-eabi-readelf.exe'

# 1) 拆库（一次即可）
& $AR -x "v2.1\example\MDK\HC32L17X.lib"

# 2) 带源码行号反汇编  —— 复原的主依据
& $OD -d -l -S <obj>.o > raw/<obj>.objdump.txt

# 3) DWARF（类型树/变量表/行号来源）
& $RE --debug-dump=info        <obj>.o > raw/<obj>.dwarf.txt
& $RE --debug-dump=decodedline <obj>.o > raw/<obj>.lines.txt
& $RE -s                       <obj>.o > raw/<obj>.symtab.txt
```

复原时对每条 `objdump -l` 的输出严格按行号归位，所以**复原出的行号与原文件一致**，可以反向核对。

## 四、目录结构

```
agent_anlyze/
├── README.md            ← 本文件（方法 / 进度 / 置信度）
├── raw/                 ← 原始素材（机器输出，不要手改）
│   ├── <obj>.objdump.txt    带行号反汇编 + 段表
│   ├── <obj>.dwarf.txt      DWARF 类型/变量/行号
│   ├── <obj>.lines.txt      .debug_line 行号表
│   ├── <obj>.symtab.txt     符号表
│   └── <obj>.funcs.csv      函数清单（名, 起始行, 结束行, 指令数）
├── tools/
│   ├── resolve_reloc.ps1    重定位解析 → raw/*.annotated.txt（符号还原版反汇编）
│   └── lcs_verify.ps1       ★ 反向验证：LCS 指令序列相似度比对
└── src/                 ← 复原出的 C 源码
    ├── params_data_bin.c
    ├── lcd_har_bin.c
    ├── sys_run_bin.c
    └── cmd_logicJudge.todo.md   cmd_logicJudge 的逐段还原工作区
```

## 五、置信度标注约定

每段复原代码里的注释标记含义：

| 标记 | 含义 |
|---|---|
| `/*[复原]*/` | 语句由机器码逐条推出，**语义确定** |
| `/*[推测]*/` | 语义确定但**写法**是推测（如三元 vs if-else、`sizeof` vs 字面量） |
| `/*[行号占位]*/` | 原文件此行为空行或注释，注释内容已丢失，仅为保持行号对齐 |
| `/*[丢失]*/` | 原注释位置，内容无法恢复 |

## 六、进度

| 阶段 | 内容 | 状态 |
|---|---|---|
| 1 | 建目录、导出 8 个对象全部原始素材、函数清单 | ✅ 完成 |
| 2 | `params_data_bin.c`（1 函数） | ✅ 完成 |
| 3 | `lcd_har_bin.c`（1 函数 + 头文件类型） | ✅ 完成 |
| 4 | `eep_server_bin.c`（22 函数 / 1,711 条指令） | ✅ **22/22 完成，LCS 87.9%**（见第九节）|
| 5 | `sys_run_bin.c`（10 函数 / 2,212 B，含 `cmd_logicJudge` 1,656 B） | ✅ **10/10 已完成**（`cmd_logicJudge` 已落成可编译代码）|
| 6 | `common_util_bin.c`（10 函数 / 1,215 条，AES + split_u64 + 温度换算） | 🔶 **10/10 已落码，LCS 77.4%**（见第十节；85% 在本编译器上不可达，已论证）|
| 7 | `err_server.c`（6 函数 / 2,570 B） | ⏳ |
| 8 | `host_pc_ht_server.c`（23 函数 / 5,574 B，最大 `getData_CommTask` 2,772 B） | ⏳ |
| 9 | `comm_ht_server.c`（45 函数 / 3,354 条，40 项 `CmdTable_up` 已破解） | 🔶 **23/45 已落码**（2 个 100%；`0x000C` 95.3%、`0x0013` 95.1%、`0x0010` 94.6%、`0x0019` 93.3%、`0x0006` 93.1%、`0x001A` 91.3%、`0x000E` 90.7%、`0x0018` 76.8%、`0x000D` 72.3%、`0x000A`/`0x0016` 89.5%、`0x0015` 88.9%、`0x000F` 88.6%、`0x0017`/`0x0004`/`Up_Command` 85~86%；`0x0001` 64.5%），工作区见 `src/comm_ht_server.todo.md` |

## 七、验收方法（可自动化）+ 实测结果

因为库带行号，可以做**反向验证**：复原出的 `.c` 用 armclang 编译 → 与库里原 `.o` 的 `.text.<函数名>` 段做**指令级 diff**。

> ⚠ 工程现装 armclang **6.19**，库是 **6.24** 编的 → 做不到逐字节一致（寄存器分配、栈槽布局会差）。
> 所以用 **LCS（最长公共子序列）相似度** 作为指标：抹掉寄存器号/栈偏移后，看指令序列能对上多少。

### 验证工具

`tools/lcs_verify.ps1`（UTF-8 **带 BOM**，PS 5.1 必须）：

```powershell
# 1) 从库里解出原对象
& $armar -x v2.1\example\MDK\HC32L17X.lib sys_run_bin.o
# 2) 编译复原源码（优化档位必须 -O1，已实测 -O1 > -O2 > -O3 > -Os）
& $armclang --target=arm-arm-none-eabi -mcpu=cortex-m0plus -std=c99 `
    -fshort-enums -fshort-wchar -O1 -c -o mine.o agent_anlyze\src\sys_run_bin.c @inc
# 3) 比对
& .\agent_anlyze\tools\lcs_verify.ps1 -OrigObj sys_run_bin.o -NewObj mine.o
```

工具做三件事：`fromelf --text -c` 抽指令 → 归一化（寄存器号→`R`、立即数→`N`、
`__arm_cp.N_M` 常量池标签→`CPOOL`、行尾注释丢弃）→ 逐节求 LCS。
`.rel*` / `.ARM.exidx*` 等非代码节自动剔除。

> ★ 工具自校验：`setValveSt` / `coverDet` / `callbackInit` / `sp_board_txData` /
> `freezeCfgInit` 这 5 个**逐字节完全相同**的函数一律读出 **100%**，
> 说明该指标可信、没有系统性偏差。

### `sys_run_bin.c` 实测结果（本轮，armclang 6.19 vs 库的 6.24）

| 节 | 原指令 | 复原指令 | LCS | 相似度 | 判定 |
|---|---:|---:|---:|---:|---|
| `.text.setValveSt` | 5 | 5 | 5 | **100%** | ✅ 完美 |
| `.text.coverDet` | 5 | 5 | 5 | **100%** | ✅ 完美 |
| `.text.callbackInit` | 32 | 32 | 32 | **100%** | ✅ 完美（含 10 个常量池字） |
| `.text.sp_board_txData` | 8 | 8 | 8 | **100%** | ✅ 完美 |
| `.text.freezeCfgInit` | 24 | 24 | 24 | **100%** | ✅ 完美 |
| `.text.cmd_netUp_EN` | 32 | 30 | 29 | **90.6%** | ✅ 通过 |
| `.text.flowErr` | 40 | 42 | 36 | **85.7%** | ✅ 通过 |
| `.text.cmd_logicJudge` | 768 | 740 | 654 | **85.2%** | ✅ 通过（1,656 B 的最复杂函数）|
| `.text.ChkFlowFault` | 137 | 143 | 120 | **83.9%** | ✅ 通过 |
| `.text.uploadCfgInit` | 52 | 54 | 42 | **77.8%** | ⚠ 待微调（switch 写法）|
| **合计** | **1103** | **1083** | **955** | **86.6%** | |

编译检查：`armclang -std=c99 -O1 -mcpu=cortex-m0plus -fshort-enums -fshort-wchar`
**0 错误 0 警告**。

### 为什么不是 100%

库是 armclang **6.24** 编的，工程装的是 **6.19**。同一个 C 源在两个版本上会差：
寄存器分配顺序、栈槽布局、`switch` 跳转表位置、部分等价变换（如 `if` vs `三元`）。
归一化抹掉了前两类，但**代码条数本身**也可能差几条。

一个典型例子：`upload` 的 5 个分支在原源码里是**五份展开**（每份自带一遍错峰代码 +
一次 `cmd_netUp_EN()` 内联）。第一版复原抽了公共函数，导致复原代码只有 525 条
（原 768 条），相似度 50.8%；改回五份展开后升到 **85.2%**。
这类"源码形态"信息只能靠代码条数反推。
---

## 八、`err_server.c` 复原结果（本轮）

`err_server.o`：59 个 `.text.*` 节 / 4,108 B / 1,677 条指令。

| 分组 | 函数 | 指令 | 匹配 |
|---|---|---:|---:|
| 回调注册 | `drv_errNetUp_register_cb` | 5 | **100%** |
| 关阀入口 | `ValveCloseNormal` / `ValveCloseAuth` / `ValveCloseLowBat` | 14/12/9 | **100%** |
| 查询 | `getValveCw` | 5 | **100%** |
| 状态位三件套 | 16 组 `ZT1_*_chk/_en/_dn`（47 个函数） | 428 | **100%**（逐个都 100%）|
| **已复原合计** | **53 个函数** | **473** | **100%** |
| 待复原 | `FaultActChk` 226 / `FaultClrChk` 95 / `setDetectTime` 45<br>`setState` 233 / `clearState` 237 / `checkStatus` 368 | 1,204 | — |

### 从机器码读出来的关键事实

**① 16 组状态位三件套的固定形状**

```c
bool X_chk(void) { return ZT1_Chk(MASK); }
void X_en(void)  { if (ZT1_Chk(MASK) == 0) { ZT1_Set(MASK); FaultActChk(ACT); } }
void X_dn(void)  { if (ZT1_Chk(MASK) != 0) { ZT1_Clr(MASK); LCD_err_Info_Clr(LCDBIT); } }
```

`MASK / ACT / LCDBIT` 三者的对应表（全部从汇编实测，已写入源码注释）：

| 函数族 | MASK | ACT | 清哪个 LCD 提示位 |
|---|---:|---:|---|
| long_no_gas | 0x01 | 0 | `INFO_BIT_VALVE_SLEEP` |
| big_flow | 0x02 | 1 | `INFO_BIT_VALVE_BIGFLOW` |
| power_state | 0x04 | 2 | `INFO_BIT_VALVE_LOWBAT` |
| remote_close | 0x08 | 3 | 特殊（按阀门状态）|
| ultra_fault | 0x10 | 4 | `INFO_BIT_VALVE_ULTRA` |
| low_bat2 | 0x20 | 5 | `INFO_BIT_VALVE_LOWBAT` |
| low_bat1 | 0x40 | 6 | — 不清 |
| valve_closed | 0x80 | — | — 不清 |
| reverse_flow | 0x100 | 8 | `INFO_BIT_VALVE_REVERSE` |
| small_flow | 0x200 | 9 | `INFO_BIT_VALVE_SM_FLOW` |
| force_open | 0x400 | 0xA | `INFO_BIT_VALVE_FORCE_OPEN` |
| long_no_upload | 0x800 | 0xB | `INFO_BIT_VALVE_NETLOSS` |
| meter_removed | 0x1000 | 0xC | `INFO_BIT_VALVE_TAMPER` |
| valve_fault | 0x2000 | 0xD | `INFO_BIT_VALVE_FAULT` |
| cover_alarm | 0x4000 | — | `INFO_BIT_VALVE_COVER`（en/dn 直接动 `cover_alarmEn`）|
| leak_alarm | 0x8000 | 0xF | `INFO_BIT_VALVE_LEAK`（dn 不判状态，直接清）|

注意 `ACT` 里 **0xE 没有使用**（valve_fault 是 0xD，cover_alarm 干脆不调 FaultActChk）。

**② 三种关阀入口的差别只在"前置条件"**

| 函数 | 前置条件 | 置成 |
|---|---|---|
| `ValveCloseNormal` | `valve_state != 0x33` **且** `valveCtrl.forceOpenEn == 0` | `0x22` 普通关阀 |
| `ValveCloseAuth` | `valveCtrl.forceOpenEn == 0` | `0x33` 权限关阀 |
| `ValveCloseLowBat` | `valve_state != 0x33`（不管 forceOpenEn）| `0x22` 普通关阀 |

三者最后都写 `valveSt.valveState.valcloTyp = 入参`（记关阀原因）。

**③ `-DRECON_VERIFY` 开关**

`s_errNet_cb`、`valveCW` 这两个 static 的真正读写点在尚未复原的
`FaultActChk()` / `checkStatus()` 里。单独编译本文件时它们是"只写不读"，
`-O1` 会把读写当死代码消掉，导致 `drv_errNetUp_register_cb`、`getValveCw`
只剩 1~2 条指令、比对 0%。

源码里用

```c
#ifdef RECON_VERIFY
#define RECON_STATIC static volatile
#else
#define RECON_STATIC static
#endif
```

在校验时加 `-DRECON_VERIFY` 保留访存即可读出 **100%**。
等 `FaultActChk` / `checkStatus` 复原后这个开关就没用了。
### 第二轮追加（`setState` / `clearState` / `setDetectTime` / `FaultClrChk`）

| 节 | 原指令 | 复原指令 | 相似度 | 说明 |
|---|---:|---:|---:|---|
| `.text.setState` | 233 | 233 | **97%** | 16 分支 switch，每支调对应 `ZT1_*_en()`（被内联）|
| `.text.clearState` | 237 | 229 | 82.7% | 同上，调 `ZT1_*_dn()`；差 8 条是 6.24 内联了 `ZT1_remote_close_dn` 而 6.19 没有 |
| `.text.setDetectTime` | 45 | 45 | 86.7% | 条数完全一致，仅寄存器/栈帧分配不同 |
| `.text.FaultClrChk` | 95 | 58 | 46.3% | 见下面的"编译器版本行为"说明 |
| **err_server 合计** | **1677** | **1038** | **58.3%** | 57/59 个函数已实现 |

**关键结论：`setState` / `clearState` 就是 16 分支 switch 直调 `ZT1_*_en/_dn`**

从 `setState` 的 233 条指令与复原后**条数完全一致、相似度 97%** 可以确认：
原源码没有手写那 16 段"先查再置"的代码，而是

```c
void setState(uint16_t comm)
{
    switch (comm) {
    case ZT1_LONG_NO_GAS:    ZT1_long_no_gas_en();    break;
    /* ... 共 16 个 case ... */
    default: break;
    }
}
```

编译器把那 16 个 `_en` 函数**内联**进了 switch，所以汇编里看到的是展开后的样子。
`clearState` 同理，只是调 `_dn`。

**`setDetectTime` 的两个静态量需要 `RECON_VERIFY`**

`detectTime` / `newDetectFlow` / `detectFlow` 的真正读取点在还没复原的 `checkStatus()` 里，
不加 `volatile` 会被当死代码消掉（复原结果从 45 条掉到 11 条）。
注意 `#define detectFlowU32 ((volatile uint32_t *)detectFlow)` —— **cast 里也必须带 volatile**，
否则等于把 volatile 丢掉，写入照样被删。

**FaultClrChk：三种写法的实测对比**

原库（6.24）在 16 个 case 里各自保留一条 `BL`，共 95 条指令。6.19 会把相同尾合并：

| 写法 | 复原指令 | 相似度 |
|---|---:|---:|
| 逐 case 直接调 `LCD_err_Info_Clr(常量)` | 27 | 23.2%（被完全查表化）|
| `bit` 变量 + 单出口调一次 | **58** | **46.3%**（采用）|
| —— 原始（6.24 不合并） | 95 | 100% |

语义三者等价，差异纯属编译器版本的尾合并策略不同，源码层面无法消除。

`cont` 与 `INFO_BIT` 的对应表（从 0x20~0x2F 的 **16 项字节跳转表**逐项解出）：

```
0→SLEEP(1<<20)   1→BIGFLOW(1<<19)  2→LOWBAT(1<<9)   3→远程关阀特例
4→ULTRA(1<<14)   5→LOWBAT(1<<9)    6/7→不清          8→REVERSE(1<<13)
9→SM_FLOW(1<<12) 10→FORCE_OPEN     11→NETLOSS        12→TAMPER(1<<17)
13→FAULT(1<<18)  14→COVER(1<<16)   15→LEAK(1<<8)
```

注意 **cont=14（开盖）在 FaultClrChk 里确实用到**，而 `ZT1_cover_alarm_en()` 不调
`FaultActChk`，所以 0xE 这个动作码只有 `FaultClrChk` 会收到。
### 第三轮追加（`FaultActChk`）

`.text.FaultActChk`：226 条原指令 → 复原 232 条，LCS **85.3%**（err_server 合计 70.1%）。

这是 `err_server` 里最核心的函数：**状态位一置起，按动作位表决定"关什么阀 / 报不报 / 显不显 / 存不存"**。

**① 入口先查 16 项动作位表（原 0x1E0 的 16 字节）**

| cont | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| act | 0x31 | 0x31 | 0x31 | 0x30 | 0x31 | 0x34 | 0x20 | 0x00 | 0x31 | 0x31 | 0x30 | 0x31 | 0x31 | 0x31 | 0x30 | 0x11 |

位含义与 `err_server.h` 的 `ACT_*` 宏完全吻合：

```
0x01 ACT_VALVE_CLOSE   0x02 ACT_VALVE_PERM   0x04 ACT_VALVE_BAT
0x08 ACT_REPORT        0x10 ACT_DISPLAY      0x20 ACT_STORE
```

读法：
- `0x31`（cont 0~4/8/9/11~13）= 普通关阀 + 显示 + 存储
- `0x30`（cont 3/10/14）= 只显示 + 存储，**不关阀**
  - cont 3 远程关阀：阀是服务器让关的，不需要本地再关
  - cont 10 强制开阀 / cont 14 开盖：本来就不该关
- `0x34`（cont 5 二级低电）= 低电关阀 + 显示 + 存储
- `0x20`（cont 6 一级低电）= 只存储，不关阀不显示
- `0x00`（cont 7）= 什么都不做
- `0x11`（cont 15 泄漏）= 普通关阀 + 显示，**不存事件**

**② cont == 0x0E（开盖）有额外前置关阀（0x08~0x2C）**

```c
if (cont == 0x0E && covercfg.coverCfg.valveFlag == 0) {
    ValveCloseNormal(cont);   /* valveFlag: 0=开盖关阀, 1=开盖不关阀 */
    valveCW = cont;
}
```

因为 actTab[14] = 0x30 没有 CLOSE 位，所以这段不会和执行位那套重复关阀。

**③ 显示块的事件码映射（`FaultActChk` 与 `FaultClrChk` 用的是同一套）**

| cont | 0 | 1 | 2 | 3 | 4 | 5 | 6/7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| INFO_BIT | SLEEP | BIGFLOW | LOWBAT | 按阀门状态 <br>（Clr一个+Set另一个）| ULTRA | LOWBAT | **不显示** | REVERSE | SM_FLOW | FORCE_OPEN | NETLOSS | TAMPER | FAULT | COVER | LEAK |

显示前会 `lcd_disp.info_bits = 0`（掩码位在 `lcd_disp+0x2C`，与结构体布局算出来一致），
也就是"只显示这一个提示"，然后 `LCD_err_Info_Set(bit)`。

**④ 存储块的事件码映射（与 `EventAlarm_e` 逐项对上）**

| cont | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 事件码 | 0x12<br>LONG_NO_GAS | 0x02<br>BIG_FLOW | 0x01<br>BAT_DISCONNECT | 0x0E<br>REMOTE_CLOSE | 0x0B<br>ULTRA_FAULT | 0x07<br>LOW_BAT_2 | 0x06<br>LOW_BAT_1 | 不存 | 0x0C<br>REVERSE_FLOW | 0x0D<br>SMALL_FLOW | 0x10<br>FORCE_OPEN | 0x13<br>LONG_NO_UPLOAD | 不存 | 0x38<br>VALVE_FAULT | 0x19<br>COVER_ALARM | 不存 |

注意 **cont 12（拆表）和 cont 15（泄漏）虽然有 STORE 位，但事件码表里是"不存"**。
### 第四轮追加：`checkStatus` —— `err_server` 收官

`.text.checkStatus`：368 条原指令 → 复原 354 条，LCS **75.5%**。
**`err_server` 现在 59/59 个函数全部落成，1624/1677 条指令，总相似度 86.7%。**

这是整个库里最长的一个状态复核函数，包含 10 个独立判定块：

| 块 | 地址 | 内容 |
|---|---|---|
| A | 0x00~0x8A | 漏气检测（`getMinCalc` 计时 + 64 位累积量差值与阈值比）|
| B | 0x8C~0xBE | 开盖报警撤销（`getCoverDet()` 说盖子合上了）|
| C | 0xD4~0xF2 | 开盖报警置起（`cover_alarmEn==1` 且 `authFlag!=0`）|
| D | 0xF4~0x148 | 两条"计数达阈值 → 置故障"（不用气 / 失联）|
| E | 0x14A~0x218 | 标况瞬时流量**三档分流** |
| F | 0x21A~0x24A | 超声波流道故障置/撤（看 `fst.val_bit` bit0）|
| G | 0x24C~0x254 | 脉冲开关同步（`fst.pulse_on = (val_bit>>5)&1`）|
| H | 0x256~0x288 | 反向流量（`val_bit` bit6 + 持续 60 秒）|
| I | 0x28C~0x2C6 | 授权开盖超时 → 报警 + 清授权 + `Eeprom_Store(24)` |
| J | 0x2C8~0x31C | 判漏气成立（前两次只报警，第 3 次才权限关阀）|

**E 块的三档门限（最有意思的一处）**

```c
uint16_t v = *(uint16_t *)((uint8_t *)&fst + 0x20);   /* fst.stdQusm 低 16 位 */

if      (v < 301) { /* 置二级低电 LOW_BAT_2 + FaultActChk(5) */ }
else if (v < 331) { /* 撤二级低电、置一级低电 LOW_BAT_1 + FaultActChk(6) */ }
else              { /* 全撤：清 LOW_BAT_2 / POWER_STATE + 清 LCD 提示 */ }
```
三档都会同步 `lcd_disp.disp_flag.BatLow`（那个字节在 `lcd_disp+0x30`，
正好是 `disp_flag` 位域，`0x20 = BatLow`）。

**J 块：漏气判定要连续 3 次才关阀**

```c
judgNum++;
if (judgNum <= 2) {                     /* 前两次只报警 */
    if (!ZT1_Chk(ZT1_LEAK_ALARM)) { ZT1_Set(ZT1_LEAK_ALARM); FaultActChk(0x0F); }
} else {                                /* 第 3 次才真关 */
    if (valveCtrl.valveCtrl.forceOpenEn == 0)
        valveSt.valveState.valve_state = 0x33;   /* 权限关阀 */
    valveSt.valveState.valcloTyp = 3;
    ZT1_Set(ZT1_REMOTE_CLOSE);
    FaultActChk(3);
    judgNum = 0;
}
```
这是一个**三次确认**的去抖设计，避免一次采样抖动就关阀。

### `err_server` 最终成绩

| 函数 | 原 | 复原 | 相似度 |
|---|---:|---:|---:|
| 47 个 `ZT1_*_chk/_en/_dn` | 428 | 428 | **100%** |
| 3 个 `ValveClose*` | 35 | 35 | **100%** |
| `drv_errNetUp_register_cb` / `getValveCw` | 10 | 10 | **100%** |
| `setState` | 233 | 233 | 97% |
| `setDetectTime` | 45 | 45 | 86.7% |
| `FaultActChk` | 226 | 232 | 85.3% |
| `clearState` | 237 | 229 | 82.7% |
| `checkStatus` | 368 | 354 | 75.5% |
| `FaultClrChk` | 95 | 58 | 46.3% |
| **合计** | **1677** | **1624** | **86.7%** |

> `FaultClrChk` 的 46.3% 前面已说明：6.19 会把 16 个 case 的 `BL` 尾合并，6.24 不会，
> 源码层面消不掉。其余 8 个函数都在 75% 以上，47+3+2 个小函数全部逐条 100%。

---

## 九、`eep_server_bin.c` 复原结果（**22/22 完成，总量 87.9%**）

基线复现：`sys_run_bin` 1103→1081 条 LCS 957（**86.8%**）、`err_server` 1677→1624 条
LCS 1454（**86.7%**），与第八节数字一致，工具链与指标均未漂移。

### 9.1 全部 22 个函数的最终实测

| 节 | 原 | 复原 | 相似度 | 备注 |
|---|---:|---:|---:|---|
| `.text.EEPROM_ReadParam` | 2 | 2 | **100%** | 空桩，只 `return 0` |
| `.text.getEveAddr` / `.text.retAddr` | 5 / 5 | 5 / 5 | **100%** | `hf_idx[3]/[2].new_addr` |
| `.text.txBzw` | 10 | 10 | **100%** | 返回 `EEPROM_Write()` 的返回值（前版写成 `return true` 是错的）|
| `.text.Eeprom_Rx_CRC` | 14 | 14 | **100%** | 读 0x36，初值 0xFFFF |
| `.text.Eeprom_Tx_Upload_Free` / `.text.Eeprom_Tx_Year` | 22 / 22 | 22 / 22 | **100%** | `txBzw()` 内联 + 整块写 |
| `.text.getTxCrc` | 18 | 18 | **100%** | 读 0x34 与魔数 `crcBz`(0x6825) 比 |
| `.text.Eeprom_Tx_CRC16` | 23 | 23 | **100%** | 逐字节写（`strb`×2 + `lsrs`）→ 源码是 `uint8_t temp[2]` |
| `.text.Eeprom_Rx_Year` | 46 | 44 | 84.8% | CRC 用 `data[82]｜data[83]<<8` 逐字节拼（`*(uint16_t*)` 会出 LDRH，对不上）|
| `.text.rxBzw` | 18 | 16 | 88.9% | 见 9.3 ①：6.19 把 `REV16(v)==0xABAC` 折叠成 `v==0xACAB` |
| `.text.read_saveEvent` | 62 | 56 | 82.3% | 越界时把 `upLoad_f.eventRecAddr` 复位到 `ADDR_EVENT_MONTH`；CRC 不符返回 1 |
| `.text.readFreezeData` | 29 | 25 | 79.3% | 边界 0xDD99 / 0xF580 = 月区首 / 月区末条地址 |
| `.text.fram_Idx_RX` | 58 | 66 | 72.7% | 两个 `const uint32_t[4]` 表的地址搬运方式不同，语义一致 |
| `.text.fram_find_end_addr` | 150 | 152 | **93.4%** | 环形缓冲二分查找"最后一条 time < endTime" |
| `.text.fram_FindAddrByTime` | 135 | 135 | **98.5%** | 镜像版："第一条 time >= stTime"，返回地址 |
| `.text.fram_RX_by_count` | 118 | 120 | **89.2%** | `js>2` 拒绝，从倒数 actualRead 条开始连读 |
| `.text.fram_RX_by_time_range` | 86 | 80 | **87.2%** | 含 `errDataJs` "CRC 允许错一次"容错 |
| `.text.fram_TX_hour` | 364 | 295 | 68.7% | 见 9.3 ④：函数体被 js 三分支重复展开两遍（count==0 / !=0），复原因抽公共段而偏短 |
| `.text.saveEvent` | 140 | 140 | **99.3%** | 事件写指针 + 上传游标维护，逐行对得上 |
| `.text.MonthHistory_Push` | 217 | 222 | **86.9%** | `(writeIdx+11)%12` 用 0x1556 定点乘法实现除以 12 |
| `.text.EEPROM_FactoryReset` | 167 | 168 | **99.4%** | 逐块清 + 写默认值，含"先算 CRC 再清零 IP"的原样行为 |
| **合计** | **1711** | **1640** | **87.9%** | 22/22 个函数全部落地 |

### 9.2 从机器码读出来的关键事实

**① 原 `eep_server.h` 的 `LOG_HOUT_LEN` 已经丢失 —— 反解出 = 16**

现在仓库里的 `eep_server.h` 引用了 `LOG_HOUT_LEN` 但**没有任何地方定义它**，所以那套
`IDX_*_ADDR` / `ADDR_*` 宏其实编不过。从机器码反解：

```
ADDR_MONTH_DAY = MOD_PARAM_END+1+4L = 56665+4L = 0xDD99  ⇒  L = 16
```

三处独立互证：
1. `.bss.hf_idx` 恰好 **64 字节 = 4×16**（`Hist_Data_Idx hf_idx[4]`）；
2. `fram_Idx_RX` 的常量池里索引区地址表是 `0x1C7,0x1D7,0x1E7,0x1F7`，步长正是 **16**；
3. `readFreezeData` 的上界常量 `0xF581 = ADDR_MONTH_DAY_END` 与推算值逐位一致。

复原时在本文件里补了 `#define LOG_HOUT_LEN 16`（仅为让宏可用）。

**② `hf_idx` 的 16 字节索引块布局（DWARF 实证）**

```c
typedef union {
    uint8_t data[16];
    struct {
        uint32_t start_time;   /* +0  */
        uint32_t new_time;     /* +4  */
        uint32_t new_addr;     /* +8  ← retAddr()/getEveAddr() 取的就是它 */
        uint16_t count;        /* +12 */
        uint16_t crc16;        /* +14 */
    } HistData_Hour;
} Hist_Data_Idx;

Hist_Data_Idx hf_idx[4];       /* [0]时区 [1]日区 [2]月区 [3]事件区，全局（非 static），64 B */
```

`retAddr()` = `hf_idx[2].new_addr`（+0x28）、`getEveAddr()` = `hf_idx[3].new_addr`（+0x38）。

> ★★ **内层 struct 必须加 `__attribute__((packed))`** —— 这是本对象最大的一次性提分点。
> 库里对 `new_addr` / `count` / `start_time` 的访问**全部是逐字节 LDRB/STRB**（例如
> `fram_find_end_addr` 里 `ldrb +8/ldb +9/ldb +10/ldb +11` 拼 `new_addr`），
> 只有对齐 1 的 packed 成员才生成这种代码。加上 packed 之后一次性提分：
> `fram_find_end_addr` 83.3%→**93.4%**、`fram_FindAddrByTime` 88.9%→**98.5%**、
> `fram_RX_by_count` 76.3%→**89.2%**、`fram_TX_hour` 60.4%→68.7%，对象总量 79.9%→**87.9%**。
>
> 同理 `fst` 也必须按 packed 结构体读：`fram_TX_hour` 里那 4 个 `split_u64` 的入参
> 是逐字节 LDRB + 移位拼出来的，用 `*(uint64_t *)` 会变成 `LDR`/`LDM`，整段对不上。
> 本项目里 `fst` 的完整定义在 `HC32L196_WZ_data.h` / `umu_data.h`，但这两个头自己就写着
> "与 `params_data.h` 重复定义冲突、不要一起 include"，所以复原文件里按 packed 视图
> 只声明用到的那几个偏移（`v0/v8/v12/v20/v26/v28/v34`）。

**③ 完整 EEPROM 地址表（编译期探针实测，`LOG_HOUT_LEN=16`）**

| 宏 | 值 | 宏 | 值 |
|---|---:|---|---:|
| `MOD_YEAR_MONTE_HIST_BZ` | 0x22 | `MOD_YEAR_MONTE_HIST` | 0xFE |
| `MOD_UPLOAD_FREE_BZ` | 0x26 | `MOD_UPLOAD_FREE` | 0x1AA |
| `MOD_CRC_ADDR_BZ` / `MOD_CRC_ADDR` | 0x34 / 0x36 | `MOD_VALVE_CTRL` / `MOD_PARAM_END` | 0x1BE / 0x1C6 |
| `IDX_HOUR_ADDR_BZ` ~ `IDX_EVENT_ADDR_BZ` | 0x2A,0x2C,0x2E,0x30 | `IDX_HOUR/DAY/MONTH/EVENT_ADDR` | 0x1C7,0x1D7,0x1E7,0x1F7 |
| `ADDR_HIST_HOUR` / `_END` | 0x207 / 0xCC9F | `ADDR_HIST_DAY` / `_END` | 0xCCA0 / 0xDD98 |
| `ADDR_MONTH_DAY` / `_END` | 0xDD99 / 0xF581 | `ADDR_EVENT_MONTH` / `_END` | 0xF582 / 0xFDB6 |

其它尺寸：`LOG_DAILY_LEN`(=sizeof(FlowDataRecord_t))=24、`EVENTERR_LEN`=7、
`YEAR_MONTH_HIST_LEN`=84、`NET_UPLOAD_FREE_LEN`=20、`MOD_PARAM_END`=0x1C6。

**④ `fram_find_end_addr` 里那 4 个 static 助手（只在 DWARF 里，全被内联）**

```c
static void     get_hist_range(uint8_t js, uint32_t *baseAddr, uint32_t *endAddr); /* 323 */
static uint16_t hist_capacity (uint32_t baseAddr, uint16_t endAddr);               /* 281 */
static uint16_t get_oldest_k  (uint32_t newAddr, uint32_t baseAddr,
                               uint16_t capacity, uint16_t count);                 /* 295 */
static uint32_t logic_idx_to_addr(uint16_t idx, uint16_t oldestK,
                                  uint32_t baseAddr, uint16_t capacity);           /* 313 */
```

- `get_hist_range`：**js=0 → 时区**（0x207/0xCC9F，容量 2161）、**js=1 → 日区**（0xCCA0/0xDD98，容量 181）
- `hist_capacity`：`(end-base)/24`，编译期折叠成 2161 / 181 字面量；区域放不下一条时返回 1
- `get_oldest_k`：`(k_new + capacity - ((n-1)%capacity)) % capacity`，`k_new=(newAddr-base)/24`
- `logic_idx_to_addr`：`base + ((idx+oldestK)%capacity)*24`

`fram_find_end_addr` 就是在这套逻辑下标上做标准二分，比较每条记录的前 4 字节（`time_bcd`）
与 `endTime`，取"最后一条 `time < endTime`"。

**⑤ `errDataJs` 的"CRC 允许错一次"容错（`fram_RX_by_time_range`）**

```c
if (crc16 != stored) {
    uint8_t n = (uint8_t)(errDataJs + 1);
    errDataJs = (n > 1) ? 0 : n;      /* 饱和到 1 */
    return (n < 2) ? 2 : 0;           /* 第一次返回 2（结束），之后返回 0 */
}
```

同一函数里 `js=0/1` 的游标越界不是报错而是**跳到该区最后一条**：
`js=0 → 0xCC87 (ADDR_HIST_HOUR_END-24)`、`js=1 → 0xDD80 (ADDR_HIST_DAY_END-24)`。

**⑥ `read_saveEvent` 的返回值是个反直觉点**

CRC 不符时机器码返回 **1**（`cmp r1,r2; bne 出口`，出口 `r0 = (crc16 != err.crc16)`），
只有"地址越界 < ADDR_EVENT_MONTH"和"EEPROM 读失败"才返回 0。原文如此，照抄。

### 9.3 与编译器版本有关、源码层面消不掉的三处

| # | 位置 | 现象 |
|---|---|---|
| ① | `rxBzw` | 6.19 把 `REV16(v) == 0xABAC` 折叠成 `v == 0xACAB`，少一条 `rev16` + 一条常量 → 88.9% |
| ② | `readFreezeData` | 6.24 先把"夹紧值"算成 `max(a,START)` 再判是否变化才写回；6.19 直接合成范围判据。等价但少 4 条 |
| ③ | `fram_Idx_RX` | 两个 `const uint32_t[4]` 表的地址搬运方式不同（6.24 两次 `adr` + 两次 `str`，6.19 多绕一拍）→ 72.7% |
| ④ | `fram_TX_hour` | 6.24 把"count==0 / !=0"两条路径各自完整展开了一遍（含各自的 js 三分支常量、各自的 txBzw 与地址重组），共 364 条；复原因把两路共用的区参数/写回抽成公共段，只剩 295 条 → 68.7%。语义等价，要提分只能刻意把两条路径复制一遍（会牺牲可读性） |

### 9.4 新工具（本轮新增）

| 工具 | 作用 |
|---|---|
| `tools/dwarf_vars.ps1` | 从 `readelf --debug-dump=info` 抽"函数名/声明行/内联标记/形参与局部变量类型"，`-Types` 还能打所有 struct/union 的成员偏移。复原时查类型不用再 grep DWARF |
| `tools/build_verify.ps1` | 一条命令完成"解库成员 → 编复原源码 → LCS 比对"，省掉 `@inc` 参数文件 |
| 编译期常量探针 | `agent_anlyze/_build/probe_*.c`：把地址宏与 `sizeof` 编成 `.long` 数组再 dump，用来与库内常量池逐项对号 |

> ⚠ 踩坑记录（本轮真踩了两次）：
> **① 不要用 `Set-Content` / `Get-Content -Raw` 改这些 `.c` 文件** —— PowerShell 5.1 会按 ANSI
> 读 UTF-8，中文注释整片变乱码、`*/` 被吃掉导致编译崩。改动一律走编辑器工具。
> **② `.ps1` 工具脚本里别写中文** —— 无 BOM 的 UTF-8 会让 PS 5.1 解析失败（`param(...)` 直接报错），
> 注释一律用英文。

### 9.5 `fram_TX_hour` 的三区常量表（最后补齐的一节）

| js | 区起始 | 末条起始（回绕门限） | 容量 | 索引块地址 | BZW 标记 |
|---|---:|---:|---:|---:|---:|
| 0 | `ADDR_HIST_HOUR` = 0x207 | `ADDR_HIST_HOUR_END-24` = 0xCC87 | 2161 | `IDX_HOUR_ADDR` = 471 | 42 |
| 1 | `ADDR_HIST_DAY` = 0xCCA0 | `ADDR_HIST_DAY_END-24` = 0xDD80 | 181 | `IDX_DAY_ADDR` = 487 | 44 |
| 2 | `ADDR_MONTH_DAY` = 0xDD99 | `ADDR_MONTH_DAY_END-24` = 0xF569 | 255 | `IDX_MONTH_ADDR` = 503 | 46 |

记录体 24 字节的来源（`split_u64(…,3).high`，即取整数部分）：

| 记录字段 | 偏移 | 来源 |
|---|---:|---|
| `time_bcd` | +0 | `Modbus_GetUnixTimestamp()` |
| `total_gas_std_h` | +4 | `fst+12` 的 u64 |
| `total_gas_work_h` | +8 | `fst+0` 的 u64 |
| `inst_flow_std` | +12 | `fst+20` 的 u32（截 u16）|
| `inst_flow_work` | +14 | `fst+8` 的 u32（截 u16）|
| `temp` | +16 | `Temp_Convert_toZs(fst+26)` |
| `press` | +18 | `fst+28` |
| `meter_sta` | +20 | `fst+34` |
| `crc16` | +22 | `Crc16Table(rec, 22)` |

`js==2`（月区）额外维护上传进度：`upLoad_f.unupload` 到 255 饱和，饱和后改把
`upLoad_f.addr` 设成 `hf_idx[2].new_addr`，再重算 `upLoad_f` 的 CRC 并调
`Eeprom_Tx_Upload_Free()`。

工作区与逐段结论见 `src/eep_server_bin.todo.md`（已转为"完成记录"）。

---

## 十、`common_util_bin.c` 复原结果（**10/10 函数已落码，总量 77.4%**）

### 10.1 先说结论：这个对象和 `eep_server_bin` 性质不同

库里的 `common_util_bin.o` 与工程现有的 `v2.1\example\server\common_util.c` **没有重叠**：
后者只有 `u32tostr` / `Crc16Table` / `FloatToBytes` 系列 / `bit_remap` /
`Battery_GetPercent` / `uint16_to_version` / `getUs`，
而库里是 **AES-128 + split_u64 + 温度换算 + bytes_to_temperature**（10 个节 / 1,215 条）。

| 节 | 原 | 复原 | 相似度 | 状态 |
|---|---:|---:|---:|---|
| `.text.temp_convert` | 19 | 19 | **100%** | ✅ |
| `.text.Temp_Convert_fromZs` | 18 | 18 | **100%** | ✅ |
| `.text.Temp_Convert_toZs` | 22 | 22 | **100%** | ✅ |
| `.text.bytes_to_temperature` | 37 | 35 | 94.6% | ✅ |
| `.text.aes_ecb_decrypt` | 62 | 62 | 93.5% | ✅ |
| `.text.aes_ecb_encrypt` | 62 | 62 | 93.5% | ✅ |
| `.text.pkcs_pad` | 21 | 17 | 81.0% | ⚠ 编译器少做一次冗余钳位 |
| `.text.split_u64` | 161 | 141 | 62.1% | ⚠ 见 10.4 |
| `.text.aes_encrypt` | 327 | 329 | **83.6%** | 条数几乎逐条命中，差在指令顺序 |
| `.text.aes_decrypt` | 486 | 420 | 69.8% | 见 10.3（inv_mix 展开方式）|
| **合计** | **1,215** | **1,125** | **77.4%** | 10/10 已落码 |

### 10.2 从机器码/DWARF 读出来的关键事实

**① 4 张 `.rodata` 常量表（已逐字节导出，见 `src/gen_sbox.inc` / `gen_rsbox.inc`）**

| 节 | 大小 | 说明 |
|---|---:|---|
| `.rodata.sbox` / `.rodata.rsbox` | 256 + 256 | AES 正/逆 S 盒，符号是 **GLOBAL HIDDEN** → 源码里是 `const uint8_t sbox[256]`，不是 static |
| `.rodata.Rcon` | 10 | `01 02 04 08 10 20 40 80 1b 36` |
| `.rodata.split_u64.divisors` | 80 | 10 个 **u64** 除数（1 … 1e9）；同一段后面（0x158）还有一份 10 个 **u32** 的副本 |

**② `split_u64` 的调用 ABI（这条对别的对象也有用）**

`SplitResult_t split_u64(const uint64_t num, uint8_t decimal_places)` 的实参落位是：

```
r0     = 结果结构体的隐藏指针（sret）
r2:r3  = num（u64 必须占偶数号寄存器对，r1 被跳过）
[sp+24]= decimal_places（寄存器用完 → 走栈）
```

所以 `eep_server` 里 `split_u64(x, 3)` 的第三个参数在机器码里是**从栈上取的**，
而不是 `movs r2, #3`——复原 `MonthHistory_Push` / `fram_TX_hour` 时就是靠这条对上的。

**③ AES 的完整函数分解（DWARF 全是 inline=inlined，没有独立节）**

```
gm2(172) gm3(173) gm9(174) gm11(175) gm13(176) gm14(177)   —— GF(2^8) 乘法
aes_key_expand(179)  add_round_key(198)  sub_bytes(203)
shift_rows(208, 局部 tmp)   mix_columns(217, 局部 t[4])
inv_sub_bytes(229)  inv_shift_rows(234, 局部 tmp)  inv_mix_columns(243, 局部 t[4])
aes_encrypt(257, 局部 s[16] + w[176])   aes_decrypt(281, 同上)
```

`aes_encrypt` / `aes_decrypt` 在库里是 GLOBAL HIDDEN 但**没写进 `common_util.h`**，
只有 `aes_ecb_encrypt` / `aes_ecb_decrypt` 调它们（重定位实证 `R_ARM_THM_CALL`）。
`s` 在 sp+208、`w` 在 sp+32（176 字节），两者都是**字节数组**，
32 位 word 全靠"4×ldrb + 移位"拼出来 —— 说明源码里用的是宏（DWARF 里没有对应函数）。

### 10.3 AES 两节的差距：一处结构性差异已修好，剩下一处是编译器行为

**已修好的关键点（+12 个百分点，总量 64.6% → 76.0%）**：

原版里三处 16 字节搬运都是 **`memcpy`**，6.24 把 `memcpy(s, in, 16)` 内联成
**4 组「4×ldrb + 移位 + str」**（因为 `in` 是参数、对齐未知，所以按字节拼词再整字存），
而 `memcpy(out, s, 16)` 则保留成 `BL __aeabi_memcpy`。我最初写成 `for (i<16) s[i]=in[i]`（字节循环），
结构完全对不上；改成 `memcpy` 之后：

| 节 | 改前 | 改后 |
|---|---:|---:|
| `aes_encrypt` | 247 条 / 63.0% | **329 条 / 83.6%**（原版 327 条，几乎逐条命中）|
| `aes_decrypt` | 338 条 / 55.6% | 420 条 / 69.8% |
| **对象总量** | 64.6% | **76.0%** |

顺带确认的形态：`aes_key_expand` 的第一句也是 `memcpy(w, key, 16)`；
内层 `w[4i+j] = w[4(i-4)+j] ^ t[j]` 是**字节循环**（不是词运算）。

**剩下 66 条（`aes_decrypt`）是 `inv_mix_columns` 的展开方式**：

原版这一段的机器码里大量出现 `ldrsb`（按符号读 s 的字节）以及每一步之间的 `sxtb`，
形如 `lsrs #7 → ands #0x1b → lsls #1 → eors`。我据此把 `gm2` 的参数改成 `int8_t` 试过，
**6.19 生成的码完全一样**，说明 `sxtb` 是 6.24 自己的选择，不是源码形态差异。

之前试过、已排除的方案（都更差，已回退）：

| 试法 | aes_encrypt | aes_decrypt |
|---|---:|---:|
| `AES_GET32/AES_PUT32` 宏手写词运算 | 60.9% | 53.7% |
| `#pragma clang loop unroll(full)` | 45.0% | 51.9% |
| `mix_columns` 4 列手工展开 | 44.7% | 44.8% |

第三项反而超长一倍 → 原版确实是**列循环**（`for (i<4)`，每轮 `i += 4`），与现用版本一致。
### 10.4 `split_u64` 50.9% → 62.1%（两轮共 +11.2 点）

函数头、参数落位、`if (num>>32)` 分支、`switch` 跳转表（0x4c 起的字节表
`03 3d 15 27 05 49 00 62`、7 个落点）全部逐条对上。

**关键修正**：7 个 case 体里算的是**整个 u64 `num`**，不是截断后的 `n` ——
机器码用的是 `__aeabi_lmul` + 魔数（64 位乘法除法），写成 `n / 10u`（u32）会让 6.19
走 32 位魔数路径，整段对不上。改成 `q = (uint32_t)(num / K); r.high = q;
r.low = (uint32_t)(num - q * K);` 后 123 → 141 条、LCS 82 → 94（**58.4%**）。

`n`（DWARF 行 77）只在 `case 0` 与 `default`（查 `divisors32[dp]`）里用。
再加 `__builtin_expect((num >> 32) != 0, 1)`（原版把 u64 路径内联在前、switch 甩到后面），\nLCS 94 → 100（**62.1%**）。剩余 61 条差距在 case 3/5/6 的魔数展开与出口布局。

### 10.4b 本轮试过但**无效或更差**、已回退的三项（避免重复踩）

| 试法 | 结果 |
|---|---|
| `gm2` 参数/返回改 `int8_t` | 6.19 生成码**完全一样**（420/339、329/275 无变化）|
| `gm2` 体重写成 `(x >> 7) & 0x1B` | **更差**：aes_decrypt 420→378、aes_encrypt 329→313（总量 77%→71.1%），已改回三元式 |
| `split_u64` 用 u32 `n` 算 case 体 | 更差（123 条 / 50.9%），改用 u64 `num` |

第二项是个反直觉的坑：`(x >> 7) & 0x1B` 看起来和机器码里的 `lsrs #7; ands #0x1b` 一一对应，
但 6.19 反而生成不同的指令序，导致后续整段错位。**改 AES 表达式时务必先跑一遍 LCS**。
### 10.5 待做（要冲到 85% 还差 98 条 LCS）

1. `aes_decrypt`（339/486）：`inv_mix_columns` 本轮已读完 330 行反汇编，
   弄清 `gm14/gm13/gm11/gm9` 的组合顺序（原版在每一步之间插了 `sxtb`，
   可能是 6.24 对 `int8_t` 中间量的处理，也可能源码用了 `char` 局部量）。
   若能把 420 → 486 条对齐到 90%，总量可达 ~85.6%。
2. `split_u64`（94/161）：头与跳转表已对上，差在 case 3/5/6 的魔数除法展开细节。
3. `pkcs_pad`（17/21）：6.24 多做了一次 `max(pad_len,2)-1` 的冗余钳位，源码层面无解。
4. 另外两个对象：`host_pc_ht_server`（28 节 / 5,574 B）、`comm_ht_server`（44 节 / 6,828 B）。

### 10.6 结论：本对象用 6.19 达不到 85%（已用 8 组实测论证）

三轮下来，缺口集中在两处，而两处都**不是源码形态问题**：

| 现象 | 证据 | 结论 |
|---|---|---|
| `memcpy(s,in,16)` 展开成 4 组 word 拷贝，但**每组内部指令顺序不同** | aes_encrypt 首块：原版 `ldrb,ldrb,lsls,adds,ldrb,lsls,ldrb,lsls,adds,adds`；6.19 交错成 `ldrb,ldrb,lsls,adds,ldrb,ldrb,lsls,adds,lsls,adds` | 纯调度差异，源码无法影响 |
| `inv_mix_columns` 每步 `gm2` 之间多一条 `sxtb` | 把 gm 系列改成 `int8_t` 入参/返回值，6.19 **生成的码一模一样**（420/339 无变化） | 6.24 专有行为 |

已试并回退的 8 组写法（全部实测）：
① word 宏手写 ② `#pragma clang loop unroll(full)` ③ mix 列手工展开 ④ `gm2(int8_t)`
⑤ `gm2` 返回 `int8_t` ⑥ `gm2` 体写 `(x>>7)&0x1B` ⑦ `split_u64` 用 u32 `n` ⑧ `split_u64` 引入 `lo` 统一出口

唯一有效的两处是结构性的：`memcpy`（+12 点）与 `__builtin_expect` 布局提示（+6 条 LCS）。

**结论**：`common_util_bin` 在 `armclang 6.19 -O1` 下的可达上限约 **77~78%**。
若必须 85%，只有两条路：(a) 换 6.24 重编；(b) 放弃"源码可读"，按机器码逐条写死
（含手写指令序），本质不再是"复原源码"。
## 八、为什么 raw/ 和 _build/mine*.txt 不入库

这两个是机器输出（objdump / readelf / 重定位注解 / 自编译对比转储），加起来 3 MB 多，还会把 GitHub 的 compare 页面刷成一堆 txt。
需要时按「三、复原方法」里的三条命令在本地重新生成即可，不要手改，也不要提交。
gent_anlyze/_build/HC32L17X.lib 与 2.1/example/MDK/HC32L17X.lib 是同一个库，只保留后者。
