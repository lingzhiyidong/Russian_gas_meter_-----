# `comm_ht_server.c` 复原工作区（23/45 函数已落码）

对象规模：**45 个 `.text.*` 节 / 3,354 条指令 / 6,828 字节**，
外加 `.rodata.CmdTable_up`（320 B = 40 项 × 8 B）。
当前已落码 7 个：

| 函数 | 原 | 复原 | 相似度 |
|---|---:|---:|---:|
| `drv_Exec_0x00C5_register_cb` | 5 | 5 | **100%** |
| `Host_Exec_0x0002`（校时） | 24 | 24 | **100%** |
| `Host_Exec_0x0003` | 32 | 29 | 84.4% |
| `Host_Exec_0x0006`（撤反向流量+强制关阀） | 29 | 29 | **93.1%** |
| `Host_Exec_0x000C`（上报 12 个月用量） | 64 | 64 | **95.3%** |
| `Host_Exec_0x0019`（设泄漏报警配置） | 60 | 58 | 93.3% |
| `Host_Exec_0x0018`（设 APN） | 95 | 86 | 76.8% |
| `Host_Exec_0x000D`（回全部配置） | 89 | 101 | 72.3% |
| `Host_Exec_0x0013`（设不用气关阀） | 41 | 41 | **95.1%** |
| `Host_Exec_0x001A`（设开盖检测配置） | 46 | 46 | 91.3% |
| `Host_Exec_0x0010`（写错峰+回告阈值） | 37 | 37 | **94.6%** |
| `Host_Exec_0x000E`（设 AES 密钥） | 43 | 41 | 90.7% |
| `Host_Exec_0x000A`（设大流量阈值） | 38 | 36 | 89.5% |
| `Host_Exec_0x0016`（设小流量阈值） | 38 | 38 | 89.5% |
| `Host_Exec_0x000F`（设失联配置） | 35 | 35 | 88.6% |
| `Host_Exec_0x0015`（校时+存时间） | 27 | 26 | 88.9% |
| `Host_Exec_0x0017`（写表号） | 29 | 27 | 86.2% |
| `Host_Exec_0x0009`（设服务器 IP） | 38 | 40 | 82.5% |
| `Host_Exec_0x0004`（强制开阀） | 21 | 21 | 85.7% |
| `Host_Exec_0x001B`（空应答） | 10 | 9 | 80.0% |
| `Up_Command` | 20 | 20 | 85% |
| `pc_tail` | 87 | 87 | 82.8% |
| `Host_Exec_0x0001` | 31 | 28 | 64.5% |

另外还写出了 4 个内联助手的完整实现：`send_ack`(145~151)、`Host_Exec_0x0002_TX`(988~995)、`E2PTX_ID`(277~281)、`E2PTX_IP`(257~265)。
其余 38 个 handler 是占位桩。

## ★ EEPROM 项号对照（`Eeprom_Store(n)`，从各 handler 的机器码实测）

| 项号 | 含义 | 出处 |
|---:|---|---|
| 2 | 表号 | `Host_Exec_0x0017`（E2PTX_ID）|
| 3 | 时间 | `Host_Exec_0x0015` |
| 13 | 服务器 IP/端口配置 | `Host_Exec_0x0009`（E2PTX_IP）|
| 9 | 失联天数配置 | `Host_Exec_0x000F` |
| 11 | 上传（错峰）配置 | `Host_Exec_0x0010` |
| 12 | 密钥配置 | `Host_Exec_0x000E` |
| 15 | 小流量关阀配置 | `Host_Exec_0x0016` |
| 17 | 不用气关阀配置 | `Host_Exec_0x0013` |
| 16 | 大流量关阀配置 | `Host_Exec_0x000A` |

## ★ 全部内联助手清单（DWARF 实证，`inline=inlined`，没有独立 .text 节）

| 助手 | 声明行 | 作用 |
|---|---:|---|
| `send_ack(comm, c)` | 145 | 回 3 字节应答：`tx_buf[17]=1/[18]=0/[19]=c` + `pc_tail(comm,20)` |
| `fill_datalen(comm,len)` | 155 | `tx_buf[17]=len 低字节`、`[18]=高字节`（**已复原**）|
| `fill_datalen` | 155 | 填长度字段 |
| `pack_flow` | 163 | 打包瞬时流量 |
| `pack_freeze_flow` | 172 | 打包冻结数据流量 |
| `pack_status` | 191 | 打包表状态字 |
| `pc_head` | 215 | 组帧头（已复原）|
| `E2PTX_IP` | 257 | 发 IP 配置帧 |
| `E2PTX_ID` | 277 | 发 ID 帧 |
| `plain_frame_head` | 700 | 简帧头 |
| `plain_frame_tail` | 721 | 简帧尾 |
| `Host_Exec_0x0002_TX` | 988 | 命令 0x02 的回包（已复原）|
| `BaseMeter_HeadFrame` | 1030 | 基表头帧 |
| `FindMaxPoint` | 1070 | 找最大点 |

复原 handler 时这些都会以 `bl` 或展开形式出现，**先认助手、再认业务**。

## ★ `UpCommObj` 字段偏移（编译期探针实测，sizeof = 1472）

```
tx_buf 0x000  rx_buf 0x3E8  tx_len 0x4E8  rx_len 0x4EA  rx_dataLen 0x4EC  tx_dataLen 0x4EE
Head 0x4F0  cmdCode 0x4F1  mid 0x4F4  comVer 0x4F8  cmd 0x4F9
netCon 0x4FA  comState 0x4FB  commCon 0x4FC  net_err 0x542  netErr_type 0x543  hostMode 0x544
imei 0x545  imsi 0x565  iccid 0x585  rssi 0x5A8  snr 0x5AC  reeiDJ 0x5B0  csq 0x5B1
realTimeCount 0x5B2  freezeCount 0x5B3  upNetEn 0x5B4  txCnt 0x5B5
addr 0x5B8  nextData 0x5BC  netDataEn 0x5BD  claseEn 0x5BE
```

探针文件：`agent_anlyze/_build/probe_upcom.c`（改完结构体要重跑一遍对号）。

## ★ 复用要点（已实测）

- **回包三件套**：`pc_head(comm)` 组帧头（`tx_buf[0]=0xA8`、`[1..2]=tx_len`、`[3..9]=表号`、
  `[10]=cmd`、`[11..14]=mid 大端`、`[15]=comVer`、`[16]=cmdCode`）；
  `pc_tail(comm, len)` 做 xor 校验 → `pkcs_pad(&tx_buf[17], len-16)` →
  `aes_ecb_encrypt(&keycfg.data[1], ...)` → CRC16 → `0x16` 帧尾。
- **命令 0x01**：`rx_buf[0]` 分三路；`code==2` 时用 `txCnt` 做 3 次重发门限；
  否则 `freezeCount = upLoad_f.uofree.unupload` 后调 `Host_0x03_TX()`。
- **命令 0x02**：`|GetUnixTimestamp(rx_buf) - Modbus_GetUnixTimestamp()| >= 6` 才校时，
  `setRtcTime()` 最多试 3 次。
- `static` 函数在还没有调用者时会被整个删掉（`pc_tail` 一开始读出 0 条），
  校验期用 `-DRECON_VERIFY` 下的非 static 函数指针引用强制保留：
  `void (*recon_keep_pc_tail)(UpCommObj *, uint16_t) = pc_tail;`

```powershell
.\agent_anlyze\tools\build_verify.ps1 -Member comm_ht_server -Src agent_anlyze\src\comm_ht_server.c -ExtraDefines
.\agent_anlyze\tools\build_verify.ps1 -Member comm_ht_server -Src agent_anlyze\src\comm_ht_server.c -Section .text.Host_Exec_0x0001 -Diff
.\agent_anlyze\tools\dwarf_vars.ps1 -Dwarf agent_anlyze\raw\comm_ht_server.dwarf.txt -Func Host_Exec_0x0001
```

> `-ExtraDefines` = 加 `-DRECON_VERIFY`（见第四节）。

## 一、符号与数据对象（符号表实证）

| 符号 | 大小/绑定 | 说明 |
|---|---|---|
| `upCom` | 1472 B **GLOBAL HIDDEN** | 头文件里的 `UpCommObj`，本文件必须定义 |
| `StdCond` / `WrkCond` | 4 B **GLOBAL HIDDEN** | 标况/工况换算系数，头文件里没有声明 → 本文件定义 `uint32_t` |
| `CmdTable_up` | 320 B **LOCAL** | 40 项分发表（static const）|
| `drv_Exec_0x00C5_cb` | 4 B **LOCAL** | 生产检测回调指针（static）|

**45 个函数里只有 `Host_Exec_0x0011` 与 `Host_Exec_0x0001_Tx` 是 GLOBAL HIDDEN
（头文件里有声明），其余 43 个全是 LOCAL（static）。**

## 二、★ `CmdTable_up` 完整映射（从对象逐项读出，不是猜的）

读取方法：`.rodata.CmdTable_up` 的 320 字节每 8 字节一项（低字节=命令码、+4=函数指针），
再用 `.rel.rodata.CmdTable_up` 的 40 条 `R_ARM_ABS32` 按顺序对齐。

| 序 | 命令码 | 处理函数 | 序 | 命令码 | 处理函数 |
|--:|---|---|--:|---|---|
| 1 | 0x01 | `Host_Exec_0x0001` | 21 | 0x18 | `Host_Exec_0x0018` |
| 2 | 0x02 | `Host_Exec_0x0002` | 22 | 0x19 | `Host_Exec_0x0019` |
| 3 | 0x03 | `Host_Exec_0x0003` | 23 | 0x1A | `Host_Exec_0x001A` |
| 4 | 0x04 | `Host_Exec_0x0004` | 24 | 0x1B | `Host_Exec_0x001B` |
| 5 | 0x05 | `Host_Exec_0x0005` | 25 | 0x0E | `Host_Exec_0x000E` |
| 6 | 0x06 | `Host_Exec_0x0006` | 26 | 0xC5 | `Host_Exec_0x00C5` |
| 7 | 0x07 | `Host_Exec_0x0007` | 27 | 0xC2 | `Host_Exec_0x30C2` |
| 8 | 0x08 | `Host_Exec_0x0008` | 28 | 0x5C | `Host_Exec_0x305C` |
| 9 | 0x09 | `Host_Exec_0x0009` | 29 | 0xF0 | `Host_Exec_0x00F0` |
| 10 | 0x0A | `Host_Exec_0x000A` | 30 | 0xF1 | `Host_Exec_0x00F1` |
| 11 | 0x0C | `Host_Exec_0x000C` | 31 | 0xF2 | `Host_Exec_0x00F2` |
| 12 | 0x0D | `Host_Exec_0x000D` | 32 | 0xF3 | `Host_Exec_0x00F3` |
| 13 | 0x0F | `Host_Exec_0x000F` | 33 | 0xF4 | `Host_Exec_0x00F4` |
| 14 | 0x10 | `Host_Exec_0x0010` | 34 | 0xF5 | `Host_Exec_0x00F5` |
| 15 | 0x11 | `Host_Exec_0x0011` | 35 | 0xF6 | `Host_Exec_0x00F6` |
| 16 | 0x13 | `Host_Exec_0x0013` | 36 | 0xF7 | `Host_Exec_0x00F7` |
| 17 | 0x14 | `Host_Exec_0x0014` | 37 | 0xF8 | `Host_Exec_0x00F8` |
| 18 | 0x15 | `Host_Exec_0x0015` | 38 | 0xF9 | `Host_Exec_0x00F9` |
| 19 | 0x16 | `Host_Exec_0x0016` | 39 | 0xFA | `Host_Exec_0x00FA` |
| 20 | 0x17 | `Host_Exec_0x0017` | 40 | 0xA5 | `Host_Exec_0x00A5` |

注意：**0x0B / 0x12 没有**；0x0E、0xC5、0xC2、0x5C、0xF0…、0xA5 排在**表尾**（无序）。

## 三、`UpCommObj` 关键偏移（头文件已注明，代码按硬编码偏移访问）

```
+0x000 tx_buf[1000]   +0x3E8 rx_buf[255]
+0x4E8 tx_len(u16)    +0x4EA rx_len(u16)   +0x4EC rx_dataLen(u16)  +0x4EE tx_dataLen(u16)
+0x4F0 Head           +0x4F1 cmdCode ★      +0x4F4 mid(u32)
+0x4F8 comVer         +0x4F9 cmd            +0x4FA netCon  +0x4FB comState
+0x4FC commCon[70]    …                     +0x5BC nextData +0x5BD netDataEn +0x5BE claseEn
```

## 四、`RECON_VERIFY` 开关（同 eep_server 的坑）

`drv_Exec_0x00C5_cb` 的真正读取点在尚未复原的 `Host_Exec_0x00C5()` 里，
单独编这个文件时它是**只写不读**，`-O1` 会把 store 当死代码消掉 →
`drv_Exec_0x00C5_register_cb` 从 5 条掉到 1 条。源码里用

```c
#ifdef RECON_VERIFY
static void (*volatile drv_Exec_0x00C5_cb)(void);
#else
static void (*drv_Exec_0x00C5_cb)(void);
#endif
```

校验时加 `-DRECON_VERIFY`（`build_verify.ps1 -ExtraDefines`）即可读出 **100%**。
注意 volatile 要加在**指针本身**上（`void (*volatile p)(void)`），
加在函数类型上会报 `incompatible function pointer types`。
等 `Host_Exec_0x00C5` 复原后这个开关就没用了。

## 五、45 个函数的 annotated 行区间（`raw\comm_ht_server.annotated.txt`）

```
    5~  43 ( 39行) Up_Command              ★已复原 85%
   44~ 401 (358行) Host_Exec_0x0011         ← fram_find_end_addr / fram_RX_by_time_range / temp_convert / bit_remap
  402~ 539 (138行) pc_tail                 ← pkcs_pad / aes_ecb_encrypt / Crc16Table / keycfg / g_dev_info
  540~ 554 ( 15行) drv_Exec_0x00C5_register_cb  ★已复原 100%
  555~ 671 (117行) Host_Exec_0x0001_Tx
  672~ 725 ( 54行) Host_Exec_0x0001
  726~ 762 ( 37行) Host_Exec_0x0002
  763~ 829 ( 67行) Host_Exec_0x0003
  830~ 874 ( 45行) Host_Exec_0x0004
  875~1005 (131行) Host_Exec_0x0005
 1006~1062 ( 57行) Host_Exec_0x0006
 1063~1202 (140行) Host_Exec_0x0007
 1203~1331 (129行) Host_Exec_0x0008
 1332~1397 ( 66行) Host_Exec_0x0009
 1398~1456 ( 59行) Host_Exec_0x000A
 1457~1543 ( 87行) Host_Exec_0x000C
 1544~1700 (157行) Host_Exec_0x000D
 1701~1764 ( 64行) Host_Exec_0x000F
 1765~1826 ( 62行) Host_Exec_0x0010
 1827~1895 ( 69行) Host_Exec_0x0013
 1896~2103 (208行) Host_Exec_0x0014
 2104~2145 ( 42行) Host_Exec_0x0015
 2146~2204 ( 59行) Host_Exec_0x0016
 2205~2256 ( 52行) Host_Exec_0x0017
 2257~2387 (131行) Host_Exec_0x0018
 2388~2479 ( 92行) Host_Exec_0x0019
 2480~2552 ( 73行) Host_Exec_0x001A
 2553~2573 ( 21行) Host_Exec_0x001B
 2574~2645 ( 72行) Host_Exec_0x000E
 2646~2683 ( 38行) Host_Exec_0x00C5
 2684~2817 (134行) Host_Exec_0x30C2
 2818~2995 (178行) Host_Exec_0x305C
 2996~3071 ( 76行) Host_Exec_0x00F0
 3072~3149 ( 78行) Host_Exec_0x00F1
 3150~3381 (232行) Host_Exec_0x00F2
 3382~3507 (126行) Host_Exec_0x00F3
 3508~3635 (128行) Host_Exec_0x00F4
 3636~3703 ( 68行) Host_Exec_0x00F5
 3704~3787 ( 84行) Host_Exec_0x00F6
 3788~3974 (187行) Host_Exec_0x00F7
 3975~4058 ( 84行) Host_Exec_0x00F8
 4059~4126 ( 68行) Host_Exec_0x00F9
 4127~4217 ( 91行) Host_Exec_0x00FA
 4218~4339 (122行) Host_Exec_0x00A5
 4340~5102 (763行) Host_0x03_TX           ← 最大的一节（582 条）
```

## 六、已知的外部依赖（重定位实证）

- `Host_Exec_0x0011`：`GetUnixTimestamp` / `fram_find_end_addr` / `fram_RX_by_time_range` /
  `UnixTimestampToBcdTime` / `__aeabi_uidiv` / `U32ToBytes_LE` / `temp_convert` /
  `bit_remap` / `pc_tail`
  （→ 它就是"按时间范围读冻结数据并组帧"的那条路径，与 eep_server 的 fram_* 直接对接）
- `pc_tail`：`pkcs_pad` / `aes_ecb_encrypt` / `Crc16Table` / `keycfg` / `g_dev_info`
  （→ 回包封装：补位 → AES 加密 → CRC16 → 帧尾）

## 七、建议顺序

1. **`Host_Exec_0x0001`~`0x000A`**（10 个，约 500 条）：都是"取定长字段 → 组帧回包"的同型模板，
   先读 2~3 个找出套路，后面照抄。
2. **`pc_tail`**（87 条）：所有回包都要过它，先复原它能让后面每个函数的复用关系清楚。
3. **`Host_Exec_0x00F0`~`0x00FA`**（12 个，884 条）：另一组同型模板（冻结数据/历史数据上报）。
4. **`Host_Exec_0x0011`**（264 条）/ **`Host_0x03_TX`**（582 条）：两个大件，放最后。
5. 每做完一个就把文件末尾对应的桩删掉，真实现写在桩上面。

## ★ 坑（第 14 轮踩的）：用正则改这个文件会很危险

这轮我想把某个函数整段替换，写了
`[regex]::Match($c, '(?s)static uint8_t Host_Exec_0x0018\(UpCommObj \*comm\).*?\n\}')`
—— 结果匹配到的是**前面的前向声明**，`.*?` 一直吃到 `Up_Command` 的收尾 `}`，
一次性删掉了"20 条前向声明 + `CmdTable_up` + `Up_Command`"。
因为 40 个 handler 只被 `CmdTable_up` 引用、`CmdTable_up` 只被 `Up_Command` 引用，
链式失效导致 40 多个节全部变成 0 条（编译却**成功**，所以只看"编译通过"发现不了）。

教训：
1. 改这个文件时**只用 `edit` 工具做精确替换**，不要用正则 + `.*?` 抓函数体；
2. 每轮结束前必须跑 **全量 LCS**（不能只看目标节），条数归零就是这种链式失效；
3. 恢复办法：把 `CmdTable_up`（40 项，见上文映射表）与 `Up_Command` 补回即可。