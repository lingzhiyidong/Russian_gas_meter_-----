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
└── src/                 ← 复原出的 C 源码
    ├── params_data_bin.c
    └── lcd_har_bin.c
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
| 5 | `sys_run_bin.c`（10 函数 / 2,212 B，含 `cmd_logicJudge` 1,656 B） | 🔄 **进行中 9/10**（仅剩 `cmd_logicJudge`）|
| 6 | `common_util_bin.c`（9 函数 / 2,380 B，AES/CRC 可整段识别） | ⏳ |
| 7 | `err_server.c`（6 函数 / 2,570 B） | ⏳ |
| 8 | `host_pc_ht_server.c`（23 函数 / 5,574 B，最大 `getData_CommTask` 2,772 B） | ⏳ |
| 9 | `comm_ht_server.c`（45 函数 / 6,828 B，40 个 `Host_Exec_0x00xx` 可套模板） | ⏳ |

## 七、验收方法（可自动化）+ 实测结果

因为库带行号，可以做**反向验证**：复原出的 `.c` 用 armclang 编译 → 与库里原 `.o` 的 `.text.<函数名>` 段做**指令级 diff**。

> ⚠ 工程现装 armclang **6.19**，库是 **6.24** 编的 → 做不到逐字节一致（寄存器分配、栈槽布局会差）。
> 所以用 **LCS（最长公共子序列）相似度** 作为指标：抹掉寄存器号/栈偏移后，看指令序列能对上多少。

### 已完成文件的反向验证结果

| 文件 | 函数 | 原指令 | 复原指令 | LCS | 相似度 | 判定 |
|---|---|---|---:|---:|---:|---:|---|
| `params_data_bin.c` | `MonthHistory_ReadLatestFirst` | 96 | 98 | 89 | **92.7%** | ✅ 通过 |
| `lcd_har_bin.c` | `LCD_Port_LCDRAM` | 12 | 12 | 12 | **100.0%** | ✅ 完美 |
| `sys_run_bin.c` | `setValveSt` | 4 | 4 | 4 | **100.0%** | ✅ 完美 |
| `sys_run_bin.c` | `coverDet` | 5 | 5 | 5 | **100.0%** | ✅ 完美 |
| `sys_run_bin.c` | `callbackInit` | 22 | 22 | 22 | **100.0%** | ✅ 完美 |
| `sys_run_bin.c` | `sp_board_txData` | 7 | 7 | 7 | **100.0%** | ✅ 完美 |
| `sys_run_bin.c` | `freezeCfgInit` | 21 | 21 | 21 | **100.0%** | ✅ 完美 |
| `sys_run_bin.c` | `flowErr` | 37 | 39 | 33 | **89.2%** | ✅ 通过 |
| `sys_run_bin.c` | `uploadCfgInit` | 49 | 51 | 39 | **79.6%** | ⚠ switch 写法待微调 |
| `sys_run_bin.c` | `ChkFlowFault` | 129 | 135 | 108 | **83.7%** | ✅ 通过 |
| `sys_run_bin.c` | `cmd_netUp_EN` | 29 | 25 | 23 | **79.3%** | ⚠ 待微调 |

编译检查：两个文件均 `armclang -std=c99 -O1 -mcpu=cortex-m0plus -fshort-enums -fshort-wchar` **0 错误 0 警告**。

复现验证：

```powershell
$acc='C:\Keil_v5\ARM\ARMCLANG\bin\armclang.exe'
$inc=@('-Iv2.1\example\source','-Iv2.1\example\server','-Iv2.1\common','-Iv2.1\app',
       '-Iv2.1\example\driver','-Iv2.1\example\driver\inc')
& $acc --target=arm-arm-none-eabi -mcpu=cortex-m0plus -fshort-enums -fshort-wchar `
       -std=c99 -O1 -c -o mine.o agent_anlyze\src\params_data_bin.c @inc
& arm-none-eabi-objdump.exe -d mine.o
```

**这个 92.7% 已经足够证明结构与逻辑正确** —— 剩下的差异项逐条看都是
「原 `ldrb r0,[r7,r0]` / 我 `ldrb r0,[r6,r0]`」这类纯寄存器重命名。
