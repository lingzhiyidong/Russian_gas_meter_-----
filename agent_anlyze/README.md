# 预编译库源码复原工程（agent_anlyze）

## 一、这是什么

本目录用于**从 `HC32L17X.lib` 复原 8 个"源码不可见"的目标文件**的 C 源码。

工程里参与最终固件的 8 个库成员，源码不在仓库（原编译机 `D:\vs\Lbs_Jj\fdw_bin\` 已不存在）：

| # | 库成员 | 原源文件名 | 链接的函数 | 代码字节 | 状态 |
|---|---|---|---:|---:|---|
| 1 | `params_data_bin.o` | `../bin\params_data_bin.c` | 1 | 200 | ✅ **已完成** |
| 2 | `lcd_har_bin.o` | `../bin\lcd_har_bin.c` | 0（已被 `lcd_har.c` 取代） | 24 | ✅ **已完成** |
| 3 | `eep_server_bin.o` | `../bin\eep_server_bin.c` | 15 | 1,872 | ⏳ 待做 |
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
| 4 | `eep_server_bin.c`（15 函数 / 1,872 B） | ⏳ |
| 5 | `sys_run_bin.c`（10 函数 / 2,212 B，含 `cmd_logicJudge` 1,656 B） | ✅ **10/10 已完成**（`cmd_logicJudge` 已落成可编译代码）|
| 6 | `common_util_bin.c`（9 函数 / 2,380 B，AES/CRC 可整段识别） | ⏳ |
| 7 | `err_server.c`（6 函数 / 2,570 B） | ⏳ |
| 8 | `host_pc_ht_server.c`（23 函数 / 5,574 B，最大 `getData_CommTask` 2,772 B） | ⏳ |
| 9 | `comm_ht_server.c`（45 函数 / 6,828 B，40 个 `Host_Exec_0x00xx` 可套模板） | ⏳ |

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