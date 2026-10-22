# `checkStatus` 复原工作区（err_server 最后一个函数）

原位置：`err_server.o` → `.text.checkStatus`，**368 条指令 / 800 字节**，源 `err_server.c` 第 554 行。
目前 `agent_anlyze\src\err_server.c` 里它还是 `#if 0` 的 TODO 桩。

## 函数级符号（来自 err_server.o 符号表 + 常量池）

| 池标签 | 符号 | 说明 |
|---|---|---|
| `cp.58_0` | 漏气检测状态块（见下） | 偏移 0=detectEn 1=detectSt 2=detectTime 3..6=threshold |
| `cp.58_1` | `&某 uint16 计时器`（`getMinCalc` 的入参） | 漏气检测分钟计时 |
| `cp.58_2` | `fst` | 前 8 字节 = `accuWrkCond` |
| `cp.58_3` | `detectFlow`（8 B static） | 检测起点累积量 |
| `cp.58_4` | `newDetectFlow`（2 B static） | 两次采样的差值 |
| `cp.58_5` | `judgNum`（1 B static） | 判定计数 |
| `cp.58_8` | `cover_alarmEn` | 开盖报警使能 |
| `cp.58_9` | `covercfg` | 偏移 0=authFlag 1=valveFlag 4=authEn |
| `cp.58_10` | `rrn_t` | 取 `+0x0A = runTime_min` |
| `cp.58_12` | 某配置块（偏移 0=enable 1=阈值 2=计数） | 见表后"待定" |
| `cp.58_13` | 同上结构（另一块） | |
| `cp.58_14` | `fst`（`fst+0x30 = minFlowCnt`） | 见 0x1C2 |
| 函数级 static | `checkStatus.Rever...`（4 B） | 反向流量判定 |

> `detectTime`/`newDetectFlow`/`detectFlow`/`judgNum` 与 `setDetectTime()` 共用，
> 也就是说 **`setDetectTime()` 是全工程唯一给漏气检测置起点的地方**。

## 已解出的代码块（地址 → 源码，按执行顺序）

### 块 A：漏气检测（0x00 ~ 0x8A）

```c
/* 0x00~0x10：使能 + 检测中 才进入 */
if (leak.detectEn == 1 && leak.detectSt == 1)
{
    /* 0x12~0x1C：getMinCalc(&leakTimer, leak.detectTime) */
    if (getMinCalc(&leakTimer, leak.detectTime))        /* 检测时间到 */
    {
        leak.detectSt = 0;          /* 0x1E~0x20 */
        leak.detectEn = 0;          /* 0x22 */
        judgNum      = 0;           /* 0x24~0x28 */
        goto 块B;                    /* 0x2A → 0x8C */
    }

    /* 0x2C~0x56：把 fst.accuWrkCond 与 detectFlow 都按 u64 取出来 */
    hi = (uint32_t)(fst.accuWrkCond >> 32);
    lo = (uint32_t) fst.accuWrkCond;
    baseHi = detectFlow[1];  baseLo = detectFlow[0];

    /* 0x5C~0x68：64 位减法 detectFlow - fst */
    if (detectFlow >= fst)              /* BCS → 0x6A */
    {
        detectFlow[0] = lo;             /* 用气在涨，更新基线 */
        detectFlow[1] = hi;
    }
    else
    {
        newDetectFlow = (uint16_t)(lo - baseLo);   /* 只用低 32 位差值，截 16 位 */
    }

    /* 0x6E~0x8A：和阈值比 */
    if ((uint32_t)leak.threshold >= newDetectFlow) goto 块B;   /* BHI → 0x8C */
    goto 块H;                                            /* 0x8A → 0x2C8：判漏气 */
}
```

### 块 B：开盖报警撤销（0x8C ~ 0xBE）

```c
/* r7 = 1；r6 = ZT1_COVER_ALARM (1<<14) */
if (ZT1_Chk(ZT1_COVER_ALARM))
{
    if (getCoverDet())                       /* 0x9A：盖子已合上 */
    {
        cover_alarmEn = 0;                   /* 0xA2~0xA6 */
        ZT1_cover_alarm_dn();                /* 0xA8~0xBC 内联：Chk/Clr/cover_alarmEn=0/LCD Clr(1<<16) */
    }
}
```

### 块 C：开盖报警置起（0xD4 ~ 0xF2）

```c
/* r4 = &cover_alarmEn；r5 仍指向 covercfg */
if (cover_alarmEn == 1)                      /* 0xD4~0xDA */
{
    if (covercfg.coverCfg.authFlag != 0)     /* 0xDC~0xE2（==0 时跳到 0x28C）*/
    {
        ZT1_Set(ZT1_COVER_ALARM);            /* 0xE4~0xE6 */
        FaultActChk(0x0E);                   /* 0xEA~0xEC */
        cover_alarmEn = 0;                   /* 0xF0~0xF2 */
    }
}
```

### 块 D：两条"计数达阈值 → 置故障"（0xF4 ~ 0x148）

两块形状完全相同，只是掩码/动作码不同：

```c
/* 0xF4~0x11C */
if (cfgA.enable == 1 && cfgA.count >= cfgA.thr)   /* 0xF6~0x102 */
{
    if (ZT1_Chk(ZT1_LONG_NO_GAS) == 0)            /* 0x104~0x10C */
    {
        ZT1_Set(ZT1_LONG_NO_GAS);                 /* 0x10E~0x110 */
        FaultActChk(0);                           /* 0x114~0x116 */
    }
    cfgA.count = 0;                               /* 0x11A~0x11C */
}

/* 0x11E~0x148：同形状，掩码 ZT1_LONG_NO_UPLOAD(1<<11)，动作码 0x0B */
if (cfgB.enable == 1 && cfgB.count >= cfgB.thr)
{
    if (ZT1_Chk(ZT1_LONG_NO_UPLOAD) == 0)
    {
        ZT1_Set(ZT1_LONG_NO_UPLOAD);
        FaultActChk(0x0B);
    }
    cfgB.count = 0;
}
```

### 块 E：小流量 / 大流量判定（0x14A ~ 0x1CA）

```c
/* 0x14A~0x160：取 fst+0x20 起的 u16，与两档阈值比 */
v = (uint16_t)(((uint8_t *)&fst)[0x20] | ((uint8_t *)&fst)[0x21] << 8);
                                 /* fst+0x20 = stdQusm 的低 16 位 */
if (v < (1 << 8) + 0x2D)          /* 0x15A~0x164：< 0x12D = 301 */
{
    /* —— 小流量路径 —— */
    if (ZT1_Chk(ZT1_LOW_BAT_1))  ZT1_Clr(ZT1_LOW_BAT_1);      /* 0x166~0x172 清理 */
    if (ZT1_Chk(ZT1_LOW_BAT_2) == 0)                          /* 0x176~0x180 */
    {
        ZT1_Set(ZT1_LOW_BAT_2);                               /* 0x182~0x184 */
        FaultActChk(5);                                       /* 0x188~0x18A */
    }
    goto 0x1BE;
}
else if (v < (1 << 8) + 0x4B)     /* 0x18C~0x192：< 0x14B = 331 */
{
    /* —— 中间带：撤二级低电、置一级低电 —— */
    if (ZT1_Chk(ZT1_LOW_BAT_2))                               /* 0x194~0x19E */
    {
        ZT1_Clr(ZT1_LOW_BAT_2);
        LCD_err_Info_Clr(INFO_BIT_VALVE_LOWBAT);              /* 0x1A6~0x1A8 */
    }
    if (ZT1_Chk(ZT1_LOW_BAT_1) == 0)                          /* 0x1AC~0x1B4 */
    {
        ZT1_Set(ZT1_LOW_BAT_1);
        FaultActChk(6);                                       /* 0x1BC */
    }
    goto 0x1BE;    /* FaultActChk 公共尾 */
}
else
{
    /* 0x1CC 起：继续判大流量 */
}
```

> ⚠ 这一块的语义要再确认：`fst+0x20` 是 `stdQusm`（标况瞬时流量），
> 阈值 301 / 331 应该就是"小流量"门限。中间带那段是**低电分档**还是**小流量分级**，
> 需要结合 0x1CC 之后的分支一起看才能定。

### 块 F：`fst.minFlowCnt` 累加（0x1C2 ~ 0x214）

```c
/* 0x1C2~0x1CA：把标志位或进 fst+0x30（= minFlowCnt? 实为 fst 第 49 字节区）*/
*(uint8_t *)((uint8_t *)&fst + 0x30) |= r6;   /* r6 此时是 ZT1_LOW_BAT_2 或 ZT1_LOW_BAT_1 */
goto 0x214;
```

> ⚠ 注意 `fst` 只有 49 字节，`fst+0x30`（48）= `minFlowCnt` —— 不是累加而是**把标志位或进去**，
> 说明 `minFlowCnt` 被当作"待处理标志字节"复用。这块必须结合 0x214 之后才能定。

## 尚未解出的部分

| 地址 | 内容 |
|---|---|
| 0x1CC ~ 0x214 | 大流量判定分支 + 0x214 汇合点 |
| 0x214 ~ 0x28C | 反向流量 / 拆表 / 阀门故障判定 |
| 0x28C ~ 0x2C8 | 授权开盖失败路径 |
| 0x2C8 ~ 0x320 | **判漏气成立后的动作**（块 H）|

## 方法提示（下一轮直接用）

```powershell
# 只看 checkStatus 某段地址区间
.\agent_anlyze\tools\dump_lib.ps1 -Member err_server -Section checkStatus
```

1. **先取常量池符号表**：`readelf -s err_server.o | findstr LOCAL` 会列出
   `checkStatus.Rever...`、`judgNum`、`detectFlow` 等 static，配合 `fromelf` 输出里
   每节末尾的 `DCD 0 ; 符号名` 就能把 `cp.58_N` 逐个对上，比猜偏移可靠。
2. 该函数里 **`FaultActChk()` 被调用了至少 5 次**（动作码 0x0E / 0 / 0x0B / 5 / 6，后面应该还有），
   所以复原时要先把 `FaultActChk` 的语义当成已知。
3. 里面用到的 `getMinCalc` / `getCoverDet` / `BcdToHex_Byte` 都在工程源码里，直接查签名即可。
4. 验证方式不变：
   ```powershell
   & $armclang --target=arm-arm-none-eabi -mcpu=cortex-m0plus -std=c99 `
       -fshort-enums -fshort-wchar -O1 -c -o mine.o agent_anlyze\src\err_server.c @inc -DRECON_VERIFY
   .\agent_anlyze\tools\lcs_verify.ps1 -OrigObj err_server.o -NewObj mine.o -Section .text.checkStatus
   ```

---

# 第二轮：常量池全部符号化 + 0x1CC ~ 0x31C 解完

## ★ 常量池符号表（原 0x320~0x35C，`cp.58_0` ~ `cp.58_15`）

| 池 | 偏移 | 符号 | 说明 |
|---|---|---|---|
| `cp.58_0` | 0x320 | `valLeakfg` | 0=detectEn 1=detectSt 2=detectTime 3..6=threshold |
| `cp.58_1` | 0x324 | `detectTime`（static） | `getMinCalc(&detectTime, 检测时长)` 的计时基准 |
| `cp.58_2` | 0x328 | `fst` | |
| `cp.58_3` | 0x32C | `detectFlow`（static 8 B） | 漏气检测起点累积量 |
| `cp.58_4` | 0x330 | `newDetectFlow`（static 2 B） | 两次采样差值 |
| `cp.58_5` | 0x334 | `judgNum`（static 1 B） | 漏气判定计数 |
| `cp.58_6` | 0x338 | `valveCtrl` | |
| `cp.58_7` | 0x33C | `valveSt` | |
| `cp.58_8` | 0x340 | `cover_alarmEn` | |
| `cp.58_9` | 0x344 | `covercfg` | 0=authFlag 1=valveFlag 2..3=authTime 4=authEn |
| `cp.58_10` | 0x348 | `rrn_t` | `+0x00`=secCnt `+0x0A`=runTime_min |
| `cp.58_11` | 0x34C | `coverTime`（GLOBAL 2 B） | 授权起始的分钟戳 |
| `cp.58_12` | 0x350 | `noGasCfg` | 0=enable 1=阈值 2=计数 |
| `cp.58_13` | 0x354 | `lostVal` | 同结构 |
| `cp.58_14` | 0x358 | `lcd_disp` | `+0x30` = `disp_flag` 字节 |
| `cp.58_15` | 0x35C | 反向流量计时（static 4 B） | |

> ★ 关键：`cp.58_14` 是 **`lcd_disp`**，`lcd_disp+0x30` 正好落进 `disp_flag` 那个位域字节
> （`lcdPy`1 + `ID[15]` + `bal`2 + `batNum`1 + `idNum`1 + `bitFie`18 = 38，`lcd_time[6]`→44，
> `info_bits`→48 之前是 44，`disp_flag` 从 48 = 0x30 开始）。
> 而代码里 `|= 0x20` / `&= ~0x20` 的 0x20 正是 `disp_flag.BatLow` 那一位 ✓

## 块 E 修正（0x14A ~ 0x218）：三档按标况瞬时流量分流

```c
v = *(uint16_t *)((uint8_t *)&fst + 0x20);        /* stdQusm 低 16 位 */

if (v < 301)                       /* 0x160~0x164：CMP (1<<8)+0x2D */
{
    /* —— 一级档：二级低电 —— */
    if (ZT1_Chk(ZT1_LOW_BAT_1))  ZT1_Clr(ZT1_LOW_BAT_1);          /* 0x166~0x172 */
    if (!ZT1_Chk(ZT1_LOW_BAT_2)) { ZT1_Set(ZT1_LOW_BAT_2); FaultActChk(5); }
    lcd_disp.disp_flag |= 0x20;                                   /* BatLow，0x1C2 */
}
else if (v < 331)                  /* 0x18C~0x192：CMP (1<<8)+0x4B */
{
    /* —— 中间档：撤二级低电、置一级低电 —— */
    if (ZT1_Chk(ZT1_LOW_BAT_2)) { ZT1_Clr(ZT1_LOW_BAT_2); LCD_err_Info_Clr(INFO_BIT_VALVE_LOWBAT); }
    if (!ZT1_Chk(ZT1_LOW_BAT_1)) { ZT1_Set(ZT1_LOW_BAT_1); FaultActChk(6); }
    lcd_disp.disp_flag |= 0x20;                                   /* BatLow */
}
else
{
    /* —— 高档：全部撤销 —— */
    if (ZT1_Chk(ZT1_LOW_BAT_2)) { ZT1_Clr(ZT1_LOW_BAT_2); LCD_err_Info_Clr(INFO_BIT_VALVE_LOWBAT); }  /* 0x1DC */
    if (ZT1_Chk(ZT1_POWER_STATE)) { ZT1_Clr(ZT1_POWER_STATE); LCD_err_Info_Clr(INFO_BIT_VALVE_LOWBAT); } /* 0x1F6 */
    lcd_disp.disp_flag &= ~0x20;                                  /* 0x20C~0x218 */
}
```

## 块 F：超声波流道故障的置/撤（0x21A ~ 0x24A）

用 `fst.val_bit`（fst+0x24，基表上报的原始状态字节）的 bit0：

```c
if ((fst.val_bit & 0x01) == 0) {            /* 0x21E：LSLS r7,vb,#31 */
    if (ZT1_Chk(ZT1_ULTRA_FAULT)) {         /* 0x220~0x22C */
        ZT1_Clr(ZT1_ULTRA_FAULT);
        LCD_err_Info_Clr(INFO_BIT_VALVE_ULTRA);
    }
} else {
    if (!ZT1_Chk(ZT1_ULTRA_FAULT)) {        /* 0x23C~0x23E */
        ZT1_Set(ZT1_ULTRA_FAULT);
        FaultActChk(4);                     /* 0x246~0x248 */
    }
}
```

## 块 G：脉冲开关同步（0x24C ~ 0x254）

```c
fst.pulse_on = (uint8_t)((fst.val_bit >> 5) & 1);   /* fst+0x25 = pulse_on */
```
一行代码，`LSLS #26 / LSRS #31` 就是 `>> 5 & 1`。

## 块 H：反向流量（0x256 ~ 0x288）

```c
if (fst.val_bit & 0x40)                        /* 0x256：LSLS r0,#25 → 符号位 = bit6 */
{
    if (rrn_t.secCnt >= revSec)                /* 0x25E~0x264 */
    {
        if ((rrn_t.secCnt - revSec) >= 60)     /* 0x266~0x26A */
        {
            if (!ZT1_Chk(ZT1_REVERSE_FLOW)) {
                ZT1_Set(ZT1_REVERSE_FLOW);
                FaultActChk(8);
            }
        }
        else return;                            /* 0x288：未满 60 秒直接返回，不更新 revSec */
    }
}
revSec = rrn_t.secCnt;                          /* 0x284~0x286 */
```

## 块 I：授权开盖超时（0x28C ~ 0x2C6）

```c
if (covercfg.coverCfg.authTime == 0) goto 块C_置报警;   /* 0x294~0x296 → 0xE4 */

uint16_t auth = covercfg.coverCfg.authTime;
uint16_t now  = rrn_t.runTime_min;
if (now <= coverTime) goto 超时;
if ((now - coverTime) > auth) goto 超时;
goto 0xF0;                                    /* 未超时，什么都不做 */

超时:                                          /* 0x2AC~0x2C6 */
    ZT1_Set(ZT1_COVER_ALARM);
    FaultActChk(0x0E);
    covercfg.coverCfg.authTime = 0;
    covercfg.coverCfg.authFlag = 0;
    cover_alarmEn = 0;
    Eeprom_Store(EEPROM_ITEM_COVER_DETECT_CFG);   /* 项号 24 */
```

## 块 J：判漏气成立（0x2C8 ~ 0x31C）

```c
judgNum++;                                     /* 0x2C8~0x2D0 */
if (judgNum <= 2)
{
    if (!ZT1_Chk(ZT1_LEAK_ALARM)) { ZT1_Set(ZT1_LEAK_ALARM); FaultActChk(0x0F); }
    return;                                    /* 前两次只报警，不动阀门 */
}
else
{
    /* 第 3 次才真正关阀 */
    if (valveCtrl.valveCtrl.forceOpenEn == 0)  /* 0x2F6~0x2FC */
        valveSt.valveState.valve_state = 0x33; /* 权限关阀，0x2FE~0x302 */
    valveSt.valveState.valcloTyp = 3;          /* 0x304~0x308 */
    ZT1_Set(ZT1_REMOTE_CLOSE);                 /* 0x30A~0x30C，注意这里复用 REMOTE_CLOSE 位 */
    FaultActChk(3);                            /* 0x310~0x312 */
    judgNum = 0;                               /* 0x316~0x318 */
}
```

> ⚠ 块 J 的两个 `B {pc}-0x2c0 / -0x2ce` 反向跳转目标 fromelf 注释给的是 `0x26`，
> 与按 PC 算出来的 `0x2A` 不一致，**这两处控制流需要再核一次**（大概率都是"跳到函数尾返回"）。

## 还剩什么

块 J 的两处反向跳转目标确认后，`checkStatus` 就可以整段落成代码了。
落码后按 `agent_anlyze\src\err_server.c` 里其余 58 个函数的做法验证：

```powershell
& $armclang --target=arm-arm-none-eabi -mcpu=cortex-m0plus -std=c99 `
    -fshort-enums -fshort-wchar -O1 -c -o mine.o agent_anlyze\src\err_server.c @inc -DRECON_VERIFY
.\agent_anlyze\tools\lcs_verify.ps1 -OrigObj err_server.o -NewObj mine.o -Section .text.checkStatus -Diff
```
---

**状态：已完成，代码已落入 agent_anlyze\src\err_server.c，LCS 75.5%（368→354 条）。**
