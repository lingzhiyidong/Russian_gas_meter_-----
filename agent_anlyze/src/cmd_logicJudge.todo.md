# `cmd_logicJudge` 分段复原工作区

> 原文件：`../bin\sys_run_bin.c`，`decl_line = 37`，源码约 523 行（37~559）
> 大小：1,656 字节 / **764 条真指令** + 20 条常量池/跳转表
> 说明：这是全工程最大的函数，按源码行号切段复原。本文档随进度更新。

## 段划分（按源码行号）

| 段 | 源码行 | annotated 行索引 | 内容 | 状态 |
|---|---|---|---|---|
| 1 | 38 ~ 186 | 71 ~ 333 | 按键处理 / 上位机窗口 / 基表发送 / 不用气计时（开头）| ✅ 已完成 |
| 2 | 180 ~ 288 | 313 ~ 585 | 不用气/失联计数 / 10分钟存时间 / 存时历史 / 冻结 switch / 上传 switch | ✅ 已完成 |
| 3 | 288 ~ 344 | 585 ~ 940 | 上传 switch 各 case（内联 `cmd_netUp_EN` ×3）/ 各 EDGE 触发 | ⏳ |
| 4 | 344 ~ 372 | 940 ~ 1066 | 内联 `flowErr`（行548~559）| ⏳ |
| 5 | 369 ~ 559 | 1066 ~ 1152 | 收尾 + 内联 `flowErr` 尾部 | ⏳ |

## 已确认的内联调用点

`annotated.txt` 里出现 `__arm_cp` 之外的符号化小函数标题，说明这些函数被内联进来了：

| 内联函数 | 出现位置（annotated 行） | 对应源码行 |
|---|---|---|
| `cmd_netUp_EN()` | 143 / 603 / 685 / 782 / 883 / 972（**6 处**）| @23~@33 |
| `sp_board_txData()` | 306 | @406 |
| `flowErr()` | 1020~1059 | @548~@559 |

---

# 段 1：源码 38 ~ 186 行

## 1.1 函数入口（行 38）

```c
38: void cmd_logicJudge(RunStatus *rs_t)
39: {
        /* r4 = rs_t, r6 = &rst */
```

## 1.2 按键处理（行 40 ~ 82）

```asm
@40  ldrb r0,[rst+2]        ; rst.sys_run_s.sys_State 低字节
     lsls r0,#31            ; 取 bit0 = run_key
     beq @104               ; run_key==0 → 整个按键块跳过
@45  getKeyFlag(&keyTime)   ; 返回 1=仍按下
     rst.sys_run_s.run.run_key = (ret & 1)
@47  if ((uint8_t)(keyTime-3) <= 1)                 // keyTime == 3 或 4
@49      lcd_err_play(22);
@50      LcdRefrDlyChk();
         keyEn = 0;                                 // 0x6c: movs r7,#0
@52  else if ((uint8_t)(keyTime-5) <= 2)            // keyTime == 5/6/7
@56      LcdRefrDlyChk();
@57      if (X == 0) { ... }                        // 见下方不确定点
@72      if (X == 0 && rs_t->mode == MODE_CALIB) {
@74          lcd_err_play(24);
@76          <某静态标志> = 1;
@75          rs_t->mode = MODE_WORK;                // rst+0x0A = 0
         }
```

**复原代码：**

```c
40:    if (rs_t->sys_run_s.run.run_key) {
41:
42:        /* keyEn / keyTime / keyToRun 是 static 局部（DWARF 行 42/43/44）*/
43:        uint8_t keyTime;
44:        uint8_t keyToRun;
45:        rs_t->sys_run_s.run.run_key = getKeyFlag(&keyTime);
46:
47:        if ((uint8_t)(keyTime - 3u) <= 1u) {           /* 3 秒 / 4 秒短按 */
48:
49:            lcd_err_play(22);
50:            LcdRefrDlyChk();
51:            keyEn = 0;
52:        } else if ((uint8_t)(keyTime - 5u) <= 2u) {    /* 5/6/7 秒长按 */
53:
54:
55:
56:            LcdRefrDlyChk();
57:            if (/* 某静态标志 */ == 0) {
58:
...
71:
72:            else if (rs_t->mode == MODE_CALIB) {
73:
74:                lcd_err_play(24);
75:                rs_t->mode = MODE_WORK;
76:                <某静态标志> = 1;
77:            }
78:        }
79:
80:        if (!rs_t->sys_run_s.run.run_key) {            /* 已松开 */
81:
82:            ...
```

> ✅ 已确认（工具修正后）：那个"静态字节"就是 **`keyEn`**。
> 常量池 `0x2FC` / `0x678` 的 `R_ARM_ABS32` 重定位都指向 `.bss.cmd_logicJudge.keyEn`。
> 原因：`ldr r0,[pc,#696]` 是**段内近偏移**，不需要 PC8 重定位，符号在常量池 `.word` 上，
> 我最初的工具把 `.word` 行连同符号一起折掉了 —— 已修正 `resolve_reloc.ps1`。

## 1.3 ★★★ 阀门驱动判据（行 82 ~ 126）—— 本段最重要的发现

```asm
@82  cmp r5,#1                      ; r5 = keyTime-3
     bhi @86                        ; keyTime ∈ {3,4} 时 → 内联 cmd_netUp_EN()
     <内联 cmd_netUp_EN() 全部展开>   ; 见 @23~@33
@86  if (keyEn) {
@88      if (rs_t->mode == MODE_CALIB)
@90          calibCommTx(0);
         else
             calibCommTx(1);
     }
@96  keyToRun = 0;
@104 ...（LCD 刷新节拍，见 §1.4）
@117 if (rs_t->valve_status == 0 && valveCloseTime >= 3) {
@119     if (valve_state == 0x22 || valve_state == 0x33) {
             rs_t->valve_status = 1;
             ValveCtrl(1);                        ; ★ 关阀
         }
     } else if (rs_t->valve_status == 1 && valveCloseTime >= 5) {
         if (valve_state == 0x11) {
             rs_t->valve_status = 0;
             ValveCtrl(0);                        ; ★ 开阀
         }
     }
```

**复原代码：**

```c
82:    if ((uint8_t)(keyTime - 3u) <= 1u) {
83:
         cmd_netUp_EN();                    /* 内联：请求一次联网上传 */
84:
85:    }
86:    if (keyEn) {
87:
88:        if (rs_t->mode == MODE_CALIB) {
89:
90:            calibCommTx(0);
91:        } else {
             calibCommTx(1);
         }
92:
93:
94:
95:
96:        keyToRun = 0;
     }
```

**★ 阀门判据（行 117 ~ 126）—— 之前只能从反汇编片段里猜，现在完整了：**

```c
        /* valveCloseTime 是 static uint8_t（DWARF 行 103），
         * 每 2 秒（LCD 刷新周期）加 1，加到 5 就封顶（lsrs #1 >= 0x7f 即 >=255 时置 5）*/
        if (rs_t->valve_status == 0 && valveCloseTime >= 3u) {
            /* 当前是"开阀"状态，且 LCD 已刷了 3 个周期（约 6 秒）
             * → 如果 EEPROM 里的阀门状态是"关阀"类，就把阀门关掉 */
            if (valveSt.valveState.valve_state == 0x22 ||
                valveSt.valveState.valve_state == 0x33) {
                rs_t->valve_status = 1;
                ValveCtrl(1);                       /* 1 = 关阀 */
            }
        } else if (rs_t->valve_status == 1 && valveCloseTime >= 5u) {
            /* 当前是"关阀"状态，且已过 5 个周期（约 10 秒）
             * → 如果 EEPROM 里的阀门状态是"开阀"，就开阀 */
            if (valveSt.valveState.valve_state == 0x11) {
                rs_t->valve_status = 0;
                ValveCtrl(0);                       /* 0 = 开阀 */
            }
        }
```

### 这条判据的意义

| | 条件 | 动作 |
|---|---|---|
| 关阀 | `rst.valve_status == 0`（当前开）<br>**且** `valveCloseTime >= 3`（约 6 秒）<br>**且** `valve_state ∈ {0x22, 0x33}` | `ValveCtrl(1)` |
| 开阀 | `rst.valve_status == 1`（当前关）<br>**且** `valveCloseTime >= 5`（约 10 秒）<br>**且** `valve_state == 0x11` | `ValveCtrl(0)` |

⚠️ **`valve_state` 只能由 `EEPROM_ReadParam()` 从 EEPROM 加载，而那个函数是 4 字节空桩
（永远返回 0、不加载任何参数）→ `valve_state` 上电后恒为 0。**

⇒ **这就是"正常运行中阀门永远不会被这套逻辑驱动"的完整证据链**：
判据本身没问题，是它的输入数据源断了。

## 1.4 LCD 刷新节拍 + 关阀计数（行 104 ~ 107，行 139 ~ 172）

```c
104:    if (getSecCalc(&lcd_time, 2)) {          /* 每 2 秒进来一次 */
105:
106:        cmd_lcdPly_EN();                     /* 请求刷一屏 */
107:        valveCloseTime = (valveCloseTime >= 0xFF ? 5 : valveCloseTime + 1);
             /* 机器码：lsrs r1,#1; cmp #0x7f → >=254 则置 5，否则 +1 */
        }
```

> 注：`valveCloseTime` 封顶值就是 **5**，正好对应"开阀要求 >= 5"。

## 1.5 上位机通讯窗口（行 139 ~ 172）

```c
139:    if (rs_t->hostStaJudge == 1) {
140:
141:        if (getMinCalc(&host_Time, 1)) host_Js++;      /* 每满 1 分钟 +1 */
142:
143:        
144:
145:        if (Host_ParseFrame()) host_Js = 0;            /* 收到有效帧就清零 */
146:
147:        if (rs_t->mode == MODE_CALIB) {
148:
149:            if (host_Js >= 60) {                       /* 标定模式给 60 分钟 */
150:
151:                calibCommTx(1);
152:                rs_t->mode = MODE_WORK;
153:            }
154:
155:
156:        } else {
157:
158:
159:            if (host_Js >= 2) {                        /* 正常模式只给 2 分钟 */
                Host_Ht_End();
                rs_t->hostStaJudge = 0;
            }
        }
172:        host_Js = 0;    /* ← 注意：上面两个分支不满足时会落到这里清零？
                             需下一轮核对控制流 */
```

## 1.6 基表发送 + 不用气计时（行 172 ~ 186）

```c
172:    if (framBuf.framEn == 1) {                 /* 有数据要发 */
173:
174:
175:        sp_board_txData();                     /* 内联：Umu_TxData(framBuf.txData, framBuf.txLen) */
         framBuf.framEn = 0;
     }

180:    if (noGasCfg.noGas.enable == 1) {
         if (rrn_t.no_flow_hour >= 24) {        /* 连续 24 小时没用气 */
185:            rrn_t.no_flow_hour = 0;
184:            ... noGasCfg 相关（下一段继续）
         }
     }
```

---

## 段 1 小结

| 项 | 结果 |
|---|---|
| 覆盖源码行 | 38 ~ 186（149 行 / 约 264 条指令）|
| 置信度 | 阀门判据 / 上位机窗口 / 基表发送 = **接近 100%**；按键块行 57/72 那个静态标志 = **待确认** |
| 新确认的硬事实 | ① `ValveCtrl` 完整判据（含 3/5 个 LCD 周期的延时门限）<br>② `valveCloseTime` 封顶 5<br>③ 标定模式上位机窗口 60 分钟 / 正常模式 2 分钟<br>④ 不用气判据 `rrn_t.no_flow_hour >= 24`<br>⑤ `cmd_netUp_EN` 在 `keyTime ∈ {3,4}` 时被内联调用 |

---

# 段 2 还原：源 180 ~ 288（`cmd_logicJudge` 中段）

覆盖标注行 313 ~ 585，约 272 条指令。本段是"周期任务/配置触发"的集中区，
全部由**时间比较**驱动，没有任何外部命令通道。

## 2.1 锚点表（源行 → 标注行）

| 源行 | 标注行 | 源行 | 标注行 | 源行 | 标注行 |
|---|---|---|---|---|---|
| 180 | 313 | 217 | 379 | 252 | 445 |
| 184 | 330(≈) | 219 | 383 | 254 | 453 |
| 186 | 337 | 220 | 386 | 260 | 481 |
| 187 | 339 | 223 | 388 | 262 | 489 |
| 192 | 339(≈) | 225 | 400 | 263 | 494 |
| 196 | 351 | 227 | 405 | 272 | 500 |
| 197 | 349 | 229 | 413 | 274 | 545 |
| 198 | 356 | 230 | 418 | 276 | 551 |
| 199 | 363 | 231 | 423 | 278 | 560 |
| 205 | 365 | 236 | 458 | 280 | 569 |
| 207 | 372 | 238 | 466 | 281 | 567 |
| 209 | 377 | 239 | 471 | 283 | 574 |
| — | — | 244 | 425 | — | — |
| — | — | 246 | 433 | — | — |

> 说明：`223` 的 `switch` 在编译后是**跳转表**，case 体按源码顺序被重排到 425 ~ 481，
> 因此标注行不单调递增（236/238/239 落在 458~471）。

---

## 2.2 不用气计数（源 180 ~ 190）

```c
180:    if (noGasCfg.noGas.enable == 1)
        {
182:        if (rrn_t.no_flow_hour >= 24)          /* 连续 24h 无流量 */
            {
184:            noGasCfg.noGas.currentDays++;      /* +0x02 */
185:            rrn_t.no_flow_hour = 0;
186:            /* 重算 3 字节 CRC16，写回 +0x03/+0x04 */
187:            Eeprom_Store(17);                  /* EEPROM_ITEM_NOGAS_CLOSE */
            }
        }
```

硬事实：
- `currentDays` 在 **`noGasCfg` + 0x02**，`crc16` 在 **+0x03/+0x04**（低字节/高字节），
  即被 CRC 覆盖的长度参数是 **3**（`enable` + `?` + `currentDays`）。
- 存储项号 **17** = `EEPROM_ITEM_NOGAS_CLOSE`。

## 2.3 失联天数计数（源 192 ~ 200）

```c
192:    if (lostVal.lostValve.lostClsEn == 1)
        {
194:        if (rrn_t.no_upload_hour >= 24)        /* 连续 24h 没上传成功 */
            {
196:            lostVal.lostValve.newLostDays++;   /* +0x02 */
197:            rrn_t.no_upload_hour = 0;
198:            /* 重算 CRC16 → +0x03/+0x04，长度参数同为 3 */
199:            Eeprom_Store(9);                   /* EEPROM_ITEM_LOST_DAYS */
            }
        }
```

`noGasCfg` 与 `lostVal` 两块**结构完全同构**：`[0]enable [1]? [2]计数值 [3][4]crc16`，
唯一差别是 EEPROM 项号（17 vs 9）。

## 2.4 每 10 分钟存一次时间（源 205 ~ 210）

```c
205:    if (getMinCalc(&timeSva, 10) != 0)         /* 分钟边界 + 10 分钟整点 */
        {
207:        if (rs_t->mode == MODE_WORK)           /* 只有工作模式才写 */
209:            Eeprom_Store(3);                   /* EEPROM_ITEM_TIME */
        }
```

- 判据变量是 `timeSva`（不是 `lcd_time`），与阀门那套 `getSecCalc` 是不同时基。
- `MODE_WORK` 比较；标定模式下**不落盘**（避免标定过程污染时间记录）。

## 2.5 存时历史标志（源 217 ~ 221）

```c
217:    if (rrn_t.upDataTime_hour != 0)
        {
219:        cmd_hourSave_EN();                     /* 整点存历史，间接调用 */
220:        rrn_t.upDataTime_hour = 0;
        }
```

`cmd_hourSave_EN()` 是回调表里的函数指针（`callbackInit` 注册），
本处是**同步直调**，不在 `NMode[]` 里——所以 `upDataTime_hour` 这个标志
只是防止重复触发，不是调度槽位。

## 2.6 冻结（freeze）配置 switch（源 223 ~ 268）

```c
223:    switch (freeze.freezeCfg.freezeType)
        {
        case 1:                                        /* @225 按月 + 按日 */
225:        if (rst.newDate[2] < freeze.freezeCfg.newDay)     break;
227:        if (rrn_t.runTime_min < freeze.freezeCfg.freezeMin) break;
229:        if (rst.enBit.sys_run.cmd_frozen == 0) cmd_frozenSave_EN();
230:        freeze.freezeCfg.newDay += freeze.freezeCfg.freezeInterval;
            break;

        case 2:                                        /* @244 按间隔分钟 */
244:        if (rrn_t.runTime_min < freeze.freezeCfg.freezeMin) break;
246:        if (rst.enBit.sys_run.cmd_frozen == 0) cmd_frozenSave_EN();
            freeze.freezeCfg.freezeMin += freeze.freezeCfg.freezeInterval;
            break;

        case 3:                                        /* @252 与 case2 同体 */
252:        if (rrn_t.runTime_min < freeze.freezeCfg.freezeMin) break;
254:        /* → 汇入 case2 的公共尾 0x266 */
            break;

        case 4:                                        /* @236 按小时 */
236:        if (rrn_t.runTime_min < freeze.freezeCfg.freezeMin) break;
238:        if (rst.enBit.sys_run.cmd_frozen == 0) cmd_frozenSave_EN();
239:        freeze.freezeCfg.freezeMin += freeze.freezeCfg.freezeInterval * 60;
            break;

        default:                                       /* @260 单次 */
260:        if (rrn_t.runTime_min < freeze.freezeCfg.freezeMin) break;
262:        if (rst.enBit.sys_run.cmd_frozen == 0) cmd_frozenSave_EN();
263:        freeze.freezeCfg.freezeMin = rrn_t.runTime_min + 60;
            break;
        }
        /* 公共出口 0x2D4：freezeMin(u16) 写回 freeze[5]/freeze[6] */
```

硬事实：
- `freezeType` 取值 **1=月+日、2=间隔分钟、3=同2、4=间隔小时、其它=单次60分钟**。
- 五种 case 的**触发判据统一**：`rrn_t.runTime_min >= freeze.freezeCfg.freezeMin`
  （case1 额外多一条 `rst.newDate[2] >= newDay` 的日门限）。
- `cmd_frozenSave_EN()` 有 `cmd_frozen` 标志做去重，与 2.5 的 `upDataTime_hour` 同一套路。
- `freezeMin` 是 **u16**，位于 `freeze.freezeCfg` +0x05/+0x06；`newDay` 在 +0x07；
  `freezeInterval` 在 +0x04 —— 与 `HC32L196_WZ_data.h` 的 `freeze` 布局完全吻合。

## 2.7 上传（upload）配置 switch（源 272 ~ 288）

```c
272:    switch (upload.uploadCfg.uploadMode)
        {
        case 1:                                        /* @274 按月 + 错峰 */
274:        if (rst.newDate[2] < upload.uploadCfg.newDay)              goto tail;
276:        if (rrn_t.runTime_min < upload.uploadCfg.uploadMin)        goto tail;
278:        if (uploadStagEn == 0)                     /* 首次进入，起错峰基准 */
                {
280:            uploadStagTime = rrn_t.secCnt;
281:            uploadStagEn   = 1;
                }
283:        if (getSecCalc(&uploadStagTime, upload.uploadCfg.staggerSec) == 0)
                    goto tail;                     /* 错峰时间未到 */
                cmd_netUp_EN();                    /* ← 内联展开，见 2.8 */
            break;
        ...
```

硬事实：
- `uploadMin` 在 **+0x08/+0x09**（u16）、`staggerSec` 在 **+0x06/+0x07**（u16）、
  `newDay` 在 **+0x0A** —— 与之前的 `upload` 布局结论一致。
- `uploadStagEn` / `uploadStagTime` 是 `cmd_logicJudge` 的**函数级 static**
  （`.bss.cmd_logicJudge.uploadStagEn`、`.bss.cmd_logicJudge.uploadStagTime`），
  在常量池有独立 `R_ARM_ABS32` 重定位 —— 已用 `resolve_reloc.ps1` 核对。
- 错峰判据用 `getSecCalc(&uploadStagTime, staggerSec)`，与 2.4 的 `getMinCalc` 同族，
  但这里传入的是**静态变量地址**而非 `lcd_time`。

## 2.8 段内第一次内联 `cmd_netUp_EN`

源码里 `cmd_netUp_EN()` 被编译器**内联展开**（它不是函数调用，而是一段
"置位联网请求 + 组帧下发" 的直插代码），因此这段代码在 5 个 case 里各出现一次。
出现位置（标注行）：**~586、~643、~7xx、~8xx**，共 4 处在段 2/3 边界上。

⚠ 因为是内联展开，**无法按 `bl` 指令反查函数名**，只能靠常量池里的
`netUp` 相关字符串/标志地址确认，这是本段置信度最低的地方（约 85%）。

## 2.9 段 2 小结

| 项 | 结果 |
|---|---|
| 覆盖源码行 | 180 ~ 288（109 行 / 约 272 条指令）|
| 置信度 | §2.2/2.3/2.4/2.6/2.7 = **接近 100%**（全靠常量池重定位 + 结构偏移交叉验证）<br>§2.5/2.8 内联展开 = **约 85%** |
| 新确认的硬事实 | ① `noGasCfg` / `lostVal` 结构同构（`[2]` 计数、`[3..4]` CRC16，CRC 长度 3）<br>② EEPROM 项号：时间=3、失联天数=9、不用气=17<br>③ 时间落盘只在 `MODE_WORK`<br>④ `freezeType` 五分支语义（1月+日 / 2分 / 3分 / 4时 / 其它单次60分）<br>⑤ 五种 freeze 共用一个 `freezeMin` u16 游标 + `cmd_frozen` 去重标志<br>⑥ `upload` 错峰靠函数级 static `uploadStagEn/uploadStagTime` + `getSecCalc`<br>⑦ `cmd_netUp_EN()` 是**内联宏式展开**，不是普通调用 |
---

# 段 2 勘误 + 关键结构实证（本节推翻前面若干估算）

## ★ 勘误 1：`sys_run` 对象没有 5 个"段"，只有 10 个独立函数节

用 `objdump -d` 的 `Disassembly of section` 边界 + DWARF `DW_TAG_subprogram`
重新对齐，`sys_run.o` 的真实构成是：

| 节区 | 标注行 | 地址范围 | 大小 | 原 `sys_run.c` 行号 | inline |
|---|---|---|---|---|---|
| `.text.cmd_netUp_EN` | 5 ~ 63 | 0x000 ~ 0x040 | 0x40 | **21** | ✅ inlined |
| `.text.cmd_logicJudge` | 65 ~ 1127 | 0x000 ~ 0x678 | **0x678** | **37** | — |
| `.text.sp_board_txData` | 1128 ~ 1147 | 0x000 ~ 0x010 | 0x10 | 404 | ✅ inlined |
| `.text.flowErr` | 1148 ~ 1217 | 0x000 ~ 0x054 | 0x54 | 546 | ✅ inlined |
| `.text.setValveSt` | 1218 ~ 1233 | 0x000 ~ 0x008 | 0x8 | 377 | — |
| `.text.coverDet` | 1234 ~ 1246 | 0x000 ~ 0x00C | 0xC | 384 | — |
| `.text.callbackInit` | 1247 ~ 1335 | 0x000 ~ 0x040 | 0x40 | 389 | — |
| `.text.freezeCfgInit` | 1336 ~ 1381 | 0x000 ~ 0x034 | 0x34 | 415 | — |
| `.text.uploadCfgInit` | 1382 ~ 1461 | 0x000 ~ 0x068 | 0x68 | 436 | — |
| `.text.ChkFlowFault` | 1462 ~ 1667 | 0x000 ~ 0x124 | 0x124 | 467 | — |

**结论：`cmd_logicJudge` 的源码范围是 37 ~ 376 行（340 行 / 1656 B），
不是之前估的 38 ~ 559 行。** 之前的 "@5xx 锚点" 实际属于 `flowErr`（声明在 546 行）
被内联展开的部分。因此：

- 段 1 = 源 37 ~ 179
- 段 2 = 源 180 ~ 288（已完成）
- 段 3 = 源 288 ~ 344（进行中）
- 段 4 = 源 344 ~ 376（收尾，很短）

## ★ 勘误 2：`cmd_logicJudge` 里比较的不是 `rst.newDate[2]`，而是 `rrn_t.runTime_min`

地址 0x192 处 `ldr r7,[pc,#392]` 的常量池落在 `0x31C`（工具未解析出符号），
但下一句 `ldrh r0,[r7,#12]` 与 `cmp r0,#24` 直接证明：

**`r7 = &rrn_t`**（`rrn_t` 偏移表：`secCnt@0`、`runTime_min@10`(u16)、
`no_flow_hour@12`、`no_upload_hour@14`）。

所以之前 §2.7 写的
`if (rst.newDate[2] < upload.uploadCfg.newDay)` 应改为
`if (rrn_t.runTime_min < upload.uploadCfg.uploadMin)`：

```c
312:    if (rrn_t.runTime_min < upload.uploadCfg.uploadMin)  goto tail;   /* 没到当天点 */
314:    if (uploadStagEn == 0) { uploadStagEn = 1; uploadStagTime = rrn_t.secCnt; }
319:    if (getSecCalc(&uploadStagTime, upload.uploadCfg.staggerSec) == 0) goto tail;
        cmd_netUp_EN();
```

`uploadMin` 是**"一天内的分钟数"**（0 ~ 1439），不是"某日"。
证据：`0x4EC` 处 `uxth r2,r1; lsrs r2,#5; cmp r2,#44; bhi 57e`
等价于 `if (v >= 1440) …`，即对 `uploadMin` 做 **1440 上界钳位**；
公共写回点 `0x57E: strb r0,[r5,#8]`（+`[r5,#9]`）就是
`upload.uploadCfg.uploadMin = v`。

`uploadCfgInit()`（源 436 ~ 466）里的 `if (uploadMin >= 1440) uploadMin = rrn_t.runTime_min;`
正好是同一套钳位逻辑的上电版本，两边互相印证。

## ★ 勘误 3：`cmd_netUp_EN()` 不是"宏"，是 **inline 函数**，已 100% 还原

DWARF 实证：`DW_AT_inline: 1 (inlined)`、`DW_AT_decl_file: 1`、`DW_AT_decl_line: 21`。
它既被内联进 `cmd_logicJudge`（4 处副本），又因 `DW_AT_external` 保留了一份
独立代码（节区 `.text.cmd_netUp_EN`，0x0 ~ 0x40）。

逐指令对照（源行 → 指令）：

| 源行 | 指令 | 还原 |
|---|---|---|
| 22 | `push {r4,lr}` | 函数序 |
| 23 | `ldrb r0,[r4,#10]` `cmp #1` `beq 3e` | `if (rst.mode == MODE_CALIB) return;` |
| 24 | `ldrb [r4,#4]; cmp #0; bne` + `ldrb [r4,#21]; cmp #0; bne` | `if (rst.netCommTxEn != 0 \|\| rst.Prod != 0) return;` |
| 26 | `movs #125; lsls #3` → 1000；`upCom + 1000`；`bl NB_CTLInit` | `NB_CTLInit(upCom.rx_buf);` |
| 27 | `bl ComStateInit` | `ComStateInit();` |
| 28 | `ldrb [r4,#0]; movs #16; orrs; strb` | `rst.enBit.sys_run.cmd_net = 1;` |
| 29 | `movs #1; strb [r4,#4]` | `rst.netCommTxEn = 1;` |
| 30 | `bl Host_Ht_End` | `Host_Ht_End();` |
| 31 | `strb r1,[r4,#7]` | `rst.hostStaJudge = 0;` |
| 32 | `ldr =.bss.host_Js; strh #0` | `host_Js = 0;` |
| 34 | `pop {r4,pc}` | 函数尾 |

还原源码（`rst` 基址 = `r4`，`dbg` 证据齐全）：

```c
/* 源 21 */
void cmd_netUp_EN(void)
{                                   /* 22 */
    if (rst.mode == MODE_CALIB) return;                      /* 23 */
    if (rst.netCommTxEn != 0 || rst.Prod != 0) return;       /* 24 */

    NB_CTLInit(upCom.rx_buf);                                /* 26 */
    ComStateInit();                                          /* 27 */
    rst.enBit.sys_run.cmd_net = 1;                           /* 28 */
    rst.netCommTxEn = 1;                                     /* 29 */
    Host_Ht_End();                                           /* 30 */
    rst.hostStaJudge = 0;                                    /* 31 */
    host_Js = 0;                                             /* 32 */
}                                   /* 34 */
```

语义小结：**"启动一轮联网上传"的总开关** —— 标定模式不传、已经在传不重入、
生产检测中不传；然后就绪网络层（`NB_CTLInit` / `ComStateInit`）、
把 `cmd_net` 命令位（`sysComm` bit 4 = `NMode[4]`）置 1、
清掉上位机窗口（`hostStaJudge`、`host_Js`）。
这也解释了为什么上位机通讯和联网上传**互斥**：谁先起，另一方就被清掉。

## ★ `RunStatus rst` 完整布局（DWARF 实证，与 sys_run.h 注释一致）

`typedef struct {…} RunStatus;` — 28 字节，`DW_AT_decl_line: 50`。

| 偏移 | 字段 | 类型 | 说明 |
|---|---|---|---|
| 0x00 | `enBit` | `SystemCommand` (u16 union) | `sysComm` 整体 / `sys_run` 位域 |
| 0x02 | `sys_run_s` | `System_RunState` (u16 union) | `sys_State` / `run` 位域（按键长短按）|
| 0x04 | `netCommTxEn` | bool | 正在上传标志（防重入）|
| 0x05 | `valve_status` | u8 | 0=开阀 1=关阀 |
| 0x06 | `keyStaJudge` | u8 | 按键逻辑开关 |
| 0x07 | `hostStaJudge` | u8 | 上位机窗口开关 |
| 0x08 | `hostRunTime` | u16 | 窗口打开时的分钟戳 |
| 0x0A | `mode` | `Mode_t` (enum) | **0=MODE_WORK，1=MODE_CALIB** |
| 0x0B | `newDate[3]` | u8[3] | 年月日（BCD，`newDate[2]`=日）|
| 0x10 | `usChanTime` | u32 | 上次收到基表帧的秒戳 |
| 0x14 | `lcdRfTm` | u8 | LCD 刷新间隔秒（初值 2）|
| 0x15 | `Prod` | u8 | 生产检测标志 |
| 0x18 | `umu_tx_time` | u32 | 向基表问询的间隔 |

`sysComm` 16 位命令位（`NMode[16]` 表，实际用 14 项）：

| bit | 名称 | 处理函数 |
|---|---|---|
| 0 | `cmd_para` | `cmd_runPara` |
| 1 | `cmd_flow` | `cmd_flowSync` |
| 2 | `cmd_lcd` | `cmd_lcdPly` |
| 3 | `cmd_bat` | `cmd_batVolt`（空桩）|
| 4 | `cmd_net` | `cmd_netUp` |
| 5 | `cmd_host` | `cmd_hostStart` |
| 6 | `cmd_frozen` | `cmd_frozenSave` |
| 7 | `cmd_hour` | `cmd_hourSave` |
| 8 | `cmd_day` | `cmd_daySave` |
| 9 | `cmd_mon` | `cmd_monthSave` |
| 10 | `cmd_key` | `cmd_keyRun` |
| 11 | `cmd_err` | `cmd_errLog` |
| 12 | `cmd_val` | `cmd_valveCtrl`（空桩）|
| 13 | `cmd_calib` | `cmd_calibProc`（空桩）|
| 14~15 | `cmd_idle` | 备用（仅用来让 sysComm≠0 阻止睡眠）|

> ⚠ 注意：`sys_run.h` 里 `enBit` 是含 `sysComm`(u16) 与 `sys_run`(位域) 的 **union**，
> 两者位宽都是 16，所以位号一致；`cmd_netUp_EN` 用 `sysComm \|= 0x0010` 与
> `cmd_net = 1` 完全等价（编译器只写低字节，因为 bit4 在低字节内）。

## ★ 常量池符号表（`cmd_logicJudge` 段内，0x308 ~ 0x32C）

| 地址 | 符号 | 用途 |
|---|---|---|
| 0x308 | `.bss.cmd_logicJudge.lcd_time` | LCD 周期计时（`getSecCalc(&lcd_time,2)`）|
| 0x30C | `.bss.cmd_logicJudge.valveCloseTime` | 关阀后经过的 LCD 周期数（封顶 5）|
| 0x310 | `valveSt` | 阀门状态全局 |
| 0x314 | `.bss.host_Time` | 上位机计时 |
| 0x318/0x31C | （未命名）| 0x31C = `&rrn_t` 等近偏移字面量 |
| 0x320 | `noGasCfg` | 不用气关阀配置 |
| 0x324 | `lostVal` | 失联配置 |
| 0x328 | `.bss.cmd_logicJudge.timeSva` | 10 分钟落盘计时 |
| 0x32C | `freeze` | 冻结配置+数据 |

`cmd_logicJudge` 函数级 static 共 **4 个**：
`lcd_time`、`valveCloseTime`、`timeSva`、`uploadStagEn`/`uploadStagTime`（后者为第 5、6 个）。

## 段 2 修正后的定稿

| 源行 | 内容 |
|---|---|
| 180 ~ 190 | `if (noGasCfg.noGas.enable==1 && rrn_t.no_flow_hour>=24)` → `currentDays++`、`no_flow_hour=0`、CRC、`Eeprom_Store(17)` |
| 192 ~ 200 | `if (lostVal.lostValve.lostClsEn==1 && rrn_t.no_upload_hour>=24)` → `newLostDays++`、`no_upload_hour=0`、CRC、`Eeprom_Store(9)` |
| 205 ~ 210 | `getMinCalc(&timeSva,10)` 且 `rs_t->mode==MODE_WORK` → `Eeprom_Store(3)` |
| 217 ~ 221 | `rrn_t.upDataTime_hour != 0` → `cmd_hourSave_EN()`、清零标志 |
| 223 ~ 268 | `freezeType` 五分支（1 月+日 / 2 分 / 3 分 / 4 时 / 其它单次 60 分），共用 `freezeMin` u16 游标 + `cmd_frozen` 去重 |
| 272 ~ 288 | `uploadMode` 分支：`rrn_t.runTime_min >= uploadMin` → 错峰 `getSecCalc(&uploadStagTime, staggerSec)` → `cmd_netUp_EN()` |
| 312 ~ 320 | 上传分支 2（同样的 `runTime_min`/错峰/`cmd_netUp_EN()`）|
| 322 ~ 343 | 上传分支 3/4：`uploadStagEn=0`、`uploadMin = uploadInterval + staggerSec/60 + uploadMin`（1440 钳位于 0x57E 写回）|
---

# 段 3 + 段 4 还原：源 288 ~ 376（`cmd_logicJudge` 收尾）

## ★ `upload` switch 跳转表已完全破解

`0x2DA` 处是分发器（源码 272 行）：

```
2DA:  ldr  r5, =upload
2DC:  ldrb r0, [r5,#0]        ; r0 = upload.uploadCfg.uploadMode
2DE:  subs r0, r0, #1         ; r0 = mode - 1
2E0:  cmp  r0, #3
2E2:  bls  2E6                ; mode ∈ 1..4 → 查表
2E4:  b    586                ; mode 0 / >4 → default 分支
2E6:  lsls r0, r0, #1
2E8:  add  r0, pc
2EA:  ldrh r0, [r0, #4]       ; 取半字表项
2EC:  lsls r0, r0, #1
2EE:  add  pc, r0             ; PC = 0x2F2 + entry*2
2F0:  .word 0x0102001F        ; 半字表：[mode1]=0x001F  [mode2]=0x0102
2F4:  .word 0x00B00063        ;         [mode3]=0x0063  [mode4]=0x00B0
```

落点计算（基址 `0x2F2`）：

| uploadMode | 表项 | 落点 | 源码行 | 分支语义 |
|---|---|---|---|---|
| 1 | 0x001F | `0x330` | **274 ~ 288** | 日门限 + 分钟门限 → 错峰 → 上传 → `newDay += uploadInterval` |
| 2 | 0x0102 | `0x4F6` | **295 ~ 307** | 分钟门限 → 错峰 → 上传 → `uploadMin += uploadInterval*60` |
| 3 | 0x0063 | `0x3B8` | **312 ~ 323** | 分钟门限 → 错峰 → 上传 → `uploadMin = uploadMin + uploadInterval + staggerSec/60` |
| 4 | 0x00B0 | `0x452` | **330 ~ 343** | 同 mode3（顺序略异，先算后清标志）|
| 其它 | — | `0x586` | **349 ~ 360** | 日变化触发（`newDate[2] != newDay`）→ 错峰 → 上传 → `newDay = newDate[2]` |

> ⚠ 修正：早前以为 `upload` switch 只有 4 个分支，实际是 **4 个具名 case + 1 个 default**，
> 共 **5 个 `cmd_netUp_EN()` 内联点**（call_line 286 / 304 / 321 / 340 / 358）。

## ★ 五个上传分支的共同骨架

每一个分支都是同一套"三段式"（只有门限判据和游标更新不同）：

```c
/* ① 门限判据 —— 不满足就 goto 5F8（函数尾） */
    if (rrn_t.runTime_min < upload.uploadCfg.uploadMin)  goto tail;   /* mode 1/2/3/4 */
    if (rst.newDate[2]  < upload.uploadCfg.newDay)       goto tail;   /* 仅 mode 1     */
    if (rst.newDate[2] == upload.uploadCfg.newDay)       goto tail;   /* default（反义）*/

/* ② 错峰（同一套代码，出现 5 次） */
    if (uploadStagEn == 0) {                       /* 源码 280/299/316/334/353 */
        uploadStagTime = rrn_t.secCnt;
        uploadStagEn   = 1;
    }
    if (getSecCalc(&uploadStagTime, upload.uploadCfg.staggerSec) == 0)
        goto tail;                                 /* 错峰未到 */

/* ③ 上传 + 推进游标 */
    cmd_netUp_EN();                                /* 内联展开 */
```

游标推进的四种写法（全部实测）：

| 分支 | 源码行 | 代码 | 汇编特征 |
|---|---|---|---|
| mode1 | 288 | `upload.newDay += upload.uploadCfg.uploadInterval;` | `ldrb[+4] + ldrb[+10] → strb[+10]`（字节加法，无进位）|
| mode2 | 307 | `upload.uploadCfg.uploadMin += upload.uploadCfg.uploadInterval * 60;` | `ldrb[+8..9]; ldrb[+4..5]; movs#60; muls; adds → strb[+8..9]` |
| mode3 | 323 | `upload.uploadCfg.uploadMin = upload.uploadCfg.uploadInterval + upload.uploadCfg.staggerSec / 60 + upload.uploadCfg.uploadMin;` | 常量池 `?__arm_cp.1_17` + `lsrs #21` = **除以 60** |
| mode4 | 341 | 同 mode3，且 `342: if (uploadMin >= 1440) uploadMin = 0;` | `uxth; lsrs #5; cmp #44; bhi` ⟺ `>= 1440` |
| default | 359 | `upload.newDay = rst.newDate[2]; uploadStagEn = 0;` | `ldrb [r4,#13]`(=rst+0x0D=`newDate[2]`) → `strb [r5,#10]` |

**公共写回点 `0x57E`**：`strb r0,[r5,#8]; lsrs r0,#8; strb r0,[r5,#9]` = `uploadMin = v`（u16 拆字节）。
它同时是 mode1/2/3/4 的汇合点，随后 `0x584: b.n 5F8`（源码 344 行）跳到函数尾。

> 注意 `?__arm_cp.1_17` 这个常量：`muls` 后 `lsrs #21` 等于 `/60`。
> 也就是 **`staggerSec / 60` 换算成分钟**，与 `uploadCfgInit()` 里
> `uploadMin = BcdToHex(uploadTime[1])*60 + BcdToHex(uploadTime[2])` 的量纲一致。

## ★ 段 4：函数尾部就是 `flowErr()` 的内联（源 548 ~ 559）

`0x5F8` 是**函数公共出口 `tail`**，也是 `flowErr()` 被内联的位置
（DWARF call_line = 367 → 目标 `flowErr` decl_line = 546）：

```c
548:    uint32_t sec = rrn_t.secCnt;                        /* ldr r4,[r7,#0] */
549:    if (rst.usChanTime == 0) rst.usChanTime = sec;      /* rst+0x10 */
550:    if (sec < rst.usChanTime) goto up;                  /* bcc → 只更新时间戳 */
552:    if (sec - rst.usChanTime < 60) goto out;            /* 未满 60 秒 */
554:    setState(0x10);                    /* ZT1_ULTRA_FAULT，bit4 */
555:    fst[8..11]  = 0;
556:    fst[20..23] = 0;
557:    fst[24..25] = 0;
558:    fst[30..31] = 0;
559:    fst[32..33] = 0;
   up:
        rst.usChanTime = sec;
   out:
        ;
```

这解释了 **bat1 / bat2 显示 000** 的机理：超声流道 60 秒没有收到基表帧 →
置 `ZT1_ULTRA_FAULT` 并把 `fst` 里那几组量（流量/标况量/声速/电流/电压）全清零，
LCD 读到 0 就显示 000。

`0x63C` 就是函数出口：`add sp,#12; pop {r4,r5,r6,r7,pc}`，源码行 **369**
→ **`cmd_logicJudge` 正文到 369 行结束**，370~376 是空行/右括号。

## ★ 热/冷分裂：源码 59 ~ 72 的代码被挪到函数外

`0x640 ~ 0x676` 这一段**在所有 return 之后**，末尾 `0x674: b.n 0x6E` 跳回函数开头附近，
是 armclang 的 cold/hot split。它对应源码 **59 ~ 72 行**（上位机窗口开启流程）：

```c
59:     <局部变量 = 1>                              /* movs r0,#1; str r0,[sp,#4] */
60:     if (rst.netCommTxEn == 1) {
62:         ec800mClose();
63:         rst.netCommTxEn = 0;
64:         rst.enBit.sysComm &= 0xEF;               /* 清 bit4 = cmd_net */
        }
66:     Host_Ht_Start();
67:     rst.hostRunTime = rrn_t.runTime_min;
68:     rst.hostStaJudge = 1;
69:     lcd_err_play(23);
71:     keyEn = 1;                                   /* .bss.cmd_logicJudge.keyEn（池 0x678）*/
72:     goto <函数开头>;
```

语义：**打开上位机通讯窗口前，先把正在跑的联网上传掐掉**
（`ec800mClose()` + 清 `cmd_net` 位），保证上位机和联网互斥；
然后开窗口、记静默起点、打提示码 23、置 `keyEn` 使能按键逻辑。

> 这与 §"cmd_netUp_EN" 里的 `Host_Ht_End()` + `host_Js = 0` 正好是一对
> **双向互斥**：谁启动谁清掉对方。

## ★ `cmd_logicJudge` 完整骨架（源 37 ~ 369）

```c
37: void cmd_logicJudge(RunStatus *rs_t)
38: {
        /* --- 局部/静态声明（行号来自 DWARF）--- */
42:     static bool     keyEn;
44:             uint8_t keyToRun;
102:    static uint32_t lcd_time;
103:    static uint8_t  valveCloseTime;
204:    static uint16_t timeSva;
269:    static bool     uploadStagEn;
270:    static uint32_t uploadStagTime;

        /* --- A. 按键（59 ~ 90）--- */
59:     ... 上位机窗口开启流程（被冷分裂到 0x640）...
84:     cmd_netUp_EN();
90:     calibCommTx(...);

        /* --- B. LCD 翻页 / 阀门关阀计时（96 ~ 126）--- */
96:     lcdRfTm 相关
104:    getSecCalc(&lcd_time, 2)       /* 每 2 秒一次 */
106:    cmd_lcdPly_EN();
107:    valveCloseTime 递增（封顶 5）
117~126 ValveCtrl 判定（关阀需 valve_status==0 且 >=3 周期 且 valve_state∈{0x22,0x33}）

        /* --- C. 上位机窗口（~174）--- */
174:    cmd_netUp_EN();

        /* --- D. 计时/落盘（180 ~ 221）--- */
180~190 不用气 24h → Eeprom_Store(17)
192~200 失联 24h   → Eeprom_Store(9)
205~210 10 分钟     → Eeprom_Store(3)（仅 MODE_WORK）
217~221 upDataTime_hour → cmd_hourSave_EN()

        /* --- E. 冻结 switch（223 ~ 268）--- */
        /* --- F. 上传 switch（272 ~ 344，5 分支）--- */
        /* --- G. 函数尾 = 内联 flowErr()（548 ~ 559）--- */
369:  }
```

## 段 3 / 段 4 小结

| 项 | 结果 |
|---|---|
| 覆盖源码行 | 288 ~ 376（88 行）+ 补齐 59~72 冷块 + 548~559 尾部 |
| 置信度 | 跳转表映射 / 5 个分支骨架 / 游标更新 / flowErr 尾部 / 冷分裂 = **接近 100%**（汇编逐条可验）<br>仅 mode3 与 mode4 的**细节差异**因编译器重排而略含推测 |
| 新确认的硬事实 | ① `uploadMode` 跳转表 `0x2F0` = `001f 0102 0063 00b0`，落点 0x330/0x4F6/0x3B8/0x452，默认 0x586<br>② 5 个分支各含一次 `cmd_netUp_EN()` 内联（286/304/321/340/358）<br>③ `staggerSec/60` 用 `?__arm_cp.1_17 + lsrs #21` 实现<br>④ `uploadMin` 1440 钳位：`uxth; lsrs #5; cmp #44; bhi`<br>⑤ 公共写回 0x57E，公共出口 0x5F8<br>⑥ `cmd_logicJudge` 正文止于 **369 行**（0x63C `add sp,#12; pop`）<br>⑦ 上位机窗口与联网上传**双向互斥**（`ec800mClose` vs `Host_Ht_End`）<br>⑧ 源码 59~72 被冷分裂到 0x640，`b.n 0x6E` 回填 |

## 下一步

1. 把 §"完整骨架"逐行展开成可编译的 `cmd_logicJudge()`，写入 `sys_run_bin.c`。
2. `ChkFlowFault`（源 467 ~ 545，0x124）已 83.7% 完成，补齐剩余 16%。
3. 复核 `freeze` switch 的 case 顺序（0x290~0x2D8 已解析：case4 用 `60*interval`，
   default 用 `runTime_min + 60`，公共写回 0x2D4）。
4. 其余 5 个对象：`eep_server` / `common_util` / `err_server` / `host_pc_ht_server` / `comm_ht_server`。
---

# 反向验证结果（`cmd_logicJudge` 落成可编译代码之后）

工具：`agent_anlyze\tools\lcs_verify.ps1`（本轮新建）

```powershell
& $armar -x v2.1\example\MDK\HC32L17X.lib sys_run_bin.o
& $armclang --target=arm-arm-none-eabi -mcpu=cortex-m0plus -std=c99 `
    -fshort-enums -fshort-wchar -O1 -c -o mine.o agent_anlyze\src\sys_run_bin.c @inc
& .\agent_anlyze\tools\lcs_verify.ps1 -OrigObj sys_run_bin.o -NewObj mine.o
```

| 节 | 原 | 复原 | LCS | 相似度 |
|---|---:|---:|---:|---:|
| `.text.cmd_logicJudge` | 768 | 740 | 654 | **85.2%** |
| `.text.cmd_netUp_EN` | 32 | 30 | 29 | 90.6% |
| `.text.callbackInit` | 32 | 32 | 32 | **100%** |
| `.text.flowErr` | 40 | 42 | 36 | 85.7% |
| `.text.ChkFlowFault` | 137 | 143 | 120 | 83.9% |
| `.text.uploadCfgInit` | 52 | 54 | 42 | 77.8% |
| `.text.freezeCfgInit` | 24 | 24 | 24 | **100%** |
| `.text.setValveSt` / `.text.coverDet` / `.text.sp_board_txData` | 5/5/8 | 5/5/8 | 同 | **100%** |
| **合计** | 1103 | 1083 | 955 | **86.6%** |

编译：`armclang 6.19`，`-std=c99 -O1 -fshort-enums -fshort-wchar`，**0 错误 0 警告**。

## 三条从"代码条数"反推出的源码形态结论

1. **`upload` switch 必须是五份展开**
   第一版把五个分支抽成"门限判据 + 公共错峰函数"，复原代码只有 525 条（原 768），
   相似度 50.8%。改回五份展开（每份自带一遍错峰 + 一次 `cmd_netUp_EN()` 内联）后
   变为 740 条 / 85.2%。
   ⇒ 原源码里**没有**抽取公共函数，就是五段重复代码。

2. **优化档位是 `-O1`**
   `-O1` 59.9% / `-O2` 58.1% / `-O3` 56.1% / `-Os` 55.8%（该组数字为改五份展开前的旧口径）。
   `-O1` 最优，与库的 `Tag_ABI_optimization_goals: Prefer Speed` 一致。

3. **`valveCloseTime` 的封顶写法**
   `lsrs r1,#1; cmp #0x7f; bcc` ⟺ `valveCloseTime >= 254` 才置 5，
   所以源码写法是 `(valveCloseTime >= 254u) ? 5u : valveCloseTime + 1u`（不是 `== 255`）。

## 工具自校验（重要）

`setValveSt` / `coverDet` / `callbackInit` / `sp_board_txData` / `freezeCfgInit`
这 5 个函数在改名前就已经做到**逐字节完全相同**，新工具对它们一律读出 **100%**。
说明 LCS 指标没有系统性偏差，剩下的 10~20% 差异是真的源码形态差异，不是噪声。

## 下一轮要做的

| 优先级 | 目标 | 现状 |
|---|---|---|
| 高 | 把 `cmd_logicJudge` 的 85.2% 往上推 | 差 28 条指令；重点查 freeze switch 与段 1 的 104~179 行 |
| 高 | `uploadCfgInit` 77.8% → 90%+ | 52 vs 54 条，switch 分支写法待调 |
| 中 | `ChkFlowFault` 83.9% | 137 vs 143 条 |
| 中 | `flowErr` 85.7% | 40 vs 42 条 |
| 低 | 其余 5 个对象（`eep_server` / `common_util` / `err_server` / `host_pc_ht_server` / `comm_ht_server`）| 未开始 |