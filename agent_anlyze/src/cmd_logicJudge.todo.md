# `cmd_logicJudge` 分段复原工作区

> 原文件：`../bin\sys_run_bin.c`，`decl_line = 37`，源码约 523 行（37~559）
> 大小：1,656 字节 / **764 条真指令** + 20 条常量池/跳转表
> 说明：这是全工程最大的函数，按源码行号切段复原。本文档随进度更新。

## 段划分（按源码行号）

| 段 | 源码行 | annotated 行索引 | 内容 | 状态 |
|---|---|---|---|---|
| 1 | 38 ~ 186 | 71 ~ 333 | 按键处理 / 上位机窗口 / 基表发送 / 不用气计时（开头）| ✅ 已完成 |
| 2 | 186 ~ 296 | 333 ~ 590 | 不用气 / 上传错峰 / 冻结 / 阀门关阀请求 | ⏳ |
| 3 | 287 ~ 344 | 643 ~ 940 | 内联 `cmd_netUp_EN` ×3 / 各种 EDGE 触发 | ⏳ |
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

> ⚠ 不确定点：行 57 / 72 里比较的那个"静态字节"地址在常量池里没有 R_ARM_THM_PC8 重定位
> （`ldr r0,[pc,#696]` 指向 0x2E2 附近，落在 `cmd_logicJudge` 自己的代码区），
> 说明它是 **`keyEn` 这个 static 的另一种寻址**，而非外部全局。待下一轮用
> `objdump -d` 的完整地址表确认。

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
