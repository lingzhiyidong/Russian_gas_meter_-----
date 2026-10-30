# `common_util_bin.c` 复原工作区（8/10 函数已落码）

当前成绩：**10/10 个函数全部落码，LCS 941/1215 = 77.4%（6.19 下的可达上限，见 README 10.6）**
（`armclang 6.19 -O1` vs 库的 6.24）。逐节数字与根因分析见 `agent_anlyze\README.md` 第十节。

```powershell
.\agent_anlyze\tools\build_verify.ps1 -Member common_util_bin -Src agent_anlyze\src\common_util_bin.c
.\agent_anlyze\tools\build_verify.ps1 -Member common_util_bin -Src agent_anlyze\src\common_util_bin.c -Section .text.aes_encrypt -Diff
.\agent_anlyze\tools\dwarf_vars.ps1 -Dwarf agent_anlyze\raw\common_util_bin.dwarf.txt -Types
```

## 一、已确认的硬事实

### 1. 这个对象与工程里的 `common_util.c` 没有重叠

`v2.1\example\server\common_util.c` 只有 `u32tostr / Crc16Table / FloatToBytes 系列 /
bit_remap / Battery_GetPercent / uint16_to_version / getUs`；
库里的 10 个节是 **AES-128 + split_u64 + 温度换算 + bytes_to_temperature**，只能复原。

### 2. 4 张 `.rodata` 常量表

| 节 | 大小 | 备注 |
|---|---:|---|
| `.rodata.sbox` / `.rodata.rsbox` | 256 + 256 | 符号 GLOBAL HIDDEN → 源码是 `const uint8_t sbox[256]`（非 static）|
| `.rodata.Rcon` | 10 | `01 02 04 08 10 20 40 80 1b 36` |
| `.rodata.split_u64.divisors` | 80 | 10 个 u64（1 … 1e9）；0x158 起另有 10 个 u32 副本 |

两张 256 字节表已用 objdump 从对象里**逐字节导出**到 `src/gen_sbox.inc` / `src/gen_rsbox.inc`
（`common_util_bin.c` 直接 `#include`），没有手抄标准表。

### 3. `split_u64` 的调用 ABI（对其它对象同样适用）

```c
SplitResult_t split_u64(const uint64_t num, uint8_t decimal_places);
```

实参落位：`r0 = 结果结构体隐藏指针(sret)`、`r2:r3 = num`（u64 占偶数号寄存器对，r1 跳过）、
`[sp+24] = decimal_places`（寄存器耗尽 → 走栈）。
`eep_server` 里 `split_u64(x, 3)` 的第三参在机器码里就是从栈上取的。

### 4. AES 的函数分解（DWARF，全部 inline=inlined）

```
gm2(172) gm3(173) gm9(174) gm11(175) gm13(176) gm14(177)
aes_key_expand(179) add_round_key(198) sub_bytes(203)
shift_rows(208) mix_columns(217) inv_sub_bytes(229) inv_shift_rows(234) inv_mix_columns(243)
aes_encrypt(257) aes_decrypt(281)
```

`aes_encrypt/aes_decrypt` 是 GLOBAL HIDDEN 但没进 `common_util.h`（只有 ecb 两函数调，
重定位 `R_ARM_THM_CALL` 实证）。`s[16]` 在 sp+208、`w[176]` 在 sp+32，都是字节数组，
32 位 word 全靠"4×ldrb+移位"拼 → 源码用宏（DWARF 无对应 subfunction）。

## 二、逐节实测

| 节 | 原 | 复原 | 相似度 |
|---|---:|---:|---:|
| `temp_convert` | 19 | 19 | **100%** |
| `Temp_Convert_fromZs` | 18 | 18 | **100%** |
| `Temp_Convert_toZs` | 22 | 22 | **100%** |
| `bytes_to_temperature` | 37 | 35 | 94.6% |
| `aes_ecb_decrypt` | 62 | 62 | 93.5% |
| `aes_ecb_encrypt` | 62 | 62 | 93.5% |
| `pkcs_pad` | 21 | 17 | 81.0% |
| `split_u64` | 161 | 141 | 62.1% |
| `aes_encrypt` | 327 | 329 | **83.6%** |
| `aes_decrypt` | 486 | 420 | 69.8% |
| **合计** | **1,215** | **943** | **64.6%** |

## 三、AES 的差距与已排除的方案

### AES（占本对象 67% 的指令）

**已修好的关键点**：原版三处 16 字节搬运都是 `memcpy`（6.24 把 `memcpy(s,in,16)` 内联成
4 组「4×ldrb + 移位 + str」，`memcpy(out,s,16)` 保留成 `BL __aeabi_memcpy`；
`memcpy(w,key,16)` 同理）。写成 `for (i<16) s[i]=in[i]` 时结构完全对不上，改成 memcpy 后：

| 节 | 改前 | 改后 |
|---|---:|---:|
| `aes_encrypt` | 247 条 / 63.0% | **329 条 / 83.6%**（原版 327 条）|
| `aes_decrypt` | 338 条 / 55.6% | 420 条 / 69.8% |

**剩下 66 条在 `inv_mix_columns`**：原版机器码里大量 `ldrsb` + 每步之间的 `sxtb`
（`lsrs #7 → ands #0x1b → lsls #1 → eors`）。把 `gm2` 参数改成 `int8_t` 实测
6.19 生成的码完全一样 → `sxtb` 是 6.24 自己的行为。

已排除的方案（都更差，已回退）：

| 试法 | aes_encrypt | aes_decrypt |
|---|---:|---:|
| `AES_GET32/AES_PUT32` 宏手写词运算 | 60.9% | 53.7% |
| `#pragma clang loop unroll(full)` | 45.0% | 51.9% |
| `mix_columns` 4 列手工展开 | 44.7% | 44.8% |

第三项超长一倍 → 原版确实是**列循环**（`for (i<4)`、`i += 4`）。
### `split_u64`（94/161，case 体要用 u64 num）

函数头、参数落位、`if (num>>32)` 分支、switch 跳转表（0x4c 字节表
`03 3d 15 27 05 49 00 62`）全部逐条对上；差的是 case 体魔数除法的展开方式。

## 四、下一步

1. `split_u64` 已改成显式 `q = n / K; r.high = q; r.low = n - q*K;`（47.2% → 50.9%）；还差的 38 条在 6.24 的魔数除法展开上。
2. AES 若必须提分，需要"写死 32 位字运算 + 逐条对齐"，等于用可读性换相似度，
   要先确认这符合"复原源码"的口径。
3. `pkcs_pad` 差 4 条：6.24 多做了 `max(pad_len,2)-1` 的冗余钳位，源码层面无解。
4. 剩余两个对象：`host_pc_ht_server`（28 节 / 5,574 B）、`comm_ht_server`（44 节 / 6,828 B）。
