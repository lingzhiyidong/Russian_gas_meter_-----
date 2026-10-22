/* =============================================================================
 * 复原自：v2.1\example\MDK\HC32L17X.lib  →  sys_run_bin.o
 * 原文件名：../bin\sys_run_bin.c
 * 原编译机：D:\vs\Lbs_Jj\fdw_bin\v2.1\example\MDK
 * 编译器  ：Arm Compiler for Embedded 6.24 (armclang)，C99，优化目标 Prefer Speed
 * 大小    ：10 个函数 / 2,212 字节 / 1,097 条指令
 *
 * ★ 本文件状态：**进行中 8/10**
 *   已完成：cmd_netUp_EN(21) / setValveSt(377) / coverDet(384) / callbackInit(389)
 *           sp_board_txData(404) / freezeCfgInit(415) / uploadCfgInit(436) / flowErr(546)
 *   待复原：cmd_logicJudge(37, 762 条指令 / 源码 37..376 共 340 行)  ← 主循环核心
 *           ChkFlowFault(467, 137 条指令)
 *
 * ★ 2024 复核修正（依据 DWARF DW_TAG_subprogram 的 decl_line + 各节字节数）：
 *   1) cmd_logicJudge 源码范围是 **37 ~ 376 行**（0x678 = 1656 B），
 *      不是早前估算的 37~559；"@5xx 锚点" 其实属于 flowErr(546) 的内联展开。
 *   2) cmd_netUp_EN 是 **inline 函数**（DW_AT_inline: 1），既被内联 7 处，
 *      又保留独立节 .text.cmd_netUp_EN（0x0~0x40）—— 已 100% 逐指令核对。
 *   3) 10 个函数各自占一个独立 .text.<name> 节，边界见
 *      agent_anlyze\src\cmd_logicJudge.todo.md 的"节区表"。
 *
 * 行号与原文件严格对齐（来自 .debug_line + DWARF decl_line）
 * 标记约定：[复原] 确定 / [推测] 写法推测 / [行号占位] 原内容已丢失
 * ==========================================================================*/

#include "stdbool.h"
#include "sys_run.h"          /* RunStatus, rst, SystemCommand, Mode_t */
#include "sysinit.h"
#include "umu_data.h"         /* fst, framBuf, ZT1_xxx */
#include "umu_ap.h"
#include "sq_board_har.h"     /* u_rxData_t, Umu_TxData */
#include "time_har.h"         /* rrn_t, BcdToHex_Byte */
#include "lcd_har.h"
#include "lcd_server.h"       /* lcd_*, LcdRefrDlyChk, Info_Code */
#include "key_har.h"          /* getKeyFlag */
#include "valve_server.h"     /* ValveCtrl */
#include "valve_har.h"
#include "err_server.h"       /* setState, clearState, checkStatus */
#include "eep_server.h"       /* Eeprom_Store, EEPROM_ITEM_xxx */
#include "host_pc_har.h"      /* upData */
#include "host_pc_ht_server.h"/* host_ht, Host_Ht_Start/End, Host_ParseFrame, ComStateInit */
#include "comm_ht_server.h"   /* upCom, Up_Command */
#include "net_har.h"          /* NB_CTLInit */
#include "params_data.h"      /* freeze, upload, valveSt, noGasCfg, lostVal */
#include "common_util.h"
#include "i2c_har.h"

/* -----------------------------------------------------------------------------
 * 【文件级变量】顺序按原文件行号还原
 * -------------------------------------------------------------------------- */

/* [复原] 行19：上位机窗口计时（分钟计数）。收到有效帧清零，满 2 分钟关窗口。
 *        DWARF: host_Js, uint16_t, decl_line 19, 静态存储 */
static uint16_t host_Js;

/* [复原] 行36：上位机窗口的"分钟时间戳"，配合 getMinCalc() 判断是否过了一分钟
 *        DWARF: host_Time, uint16_t, decl_line 36 */
static uint16_t host_Time;

/* -----------------------------------------------------------------------------
 * [完全复原] cmd_netUp_EN —— 请求跑一轮联网上传        decl_line 21，共 14 行
 *            DWARF：DW_AT_inline = 1 (inlined)，DW_AT_external = 1
 *            独立节 .text.cmd_netUp_EN 0x0 ~ 0x40（0x40 = 64 B，20 条指令）
 *
 *            逐指令核对结果（armclang，-O1，与 6.24 逐条对应）：
 *              行22 push{r4,lr} / 行34 pop{r4,pc}
 *              行23 ldrb [r4,#10] cmp #1 beq → rst.mode == MODE_CALIB
 *              行24 ldrb [r4,#4] cmp #0 bne + ldrb [r4,#21] cmp #0 bne
 *              行26 movs #125 / lsls #3 (=1000) → upCom+1000 = upCom.rx_buf
 *              行28 ldrb [r4,#0] movs #16 orrs strb → sysComm |= 0x0010 (bit4)
 *              行29 movs #1 strb [r4,#4]；行31 strb r1,[r4,#7]；行32 strh 到 host_Js
 *
 *        语义：**"启动一轮联网上传"的总开关**。三个前置条件（不是标定模式、
 *              当前没有上传在跑、不在生产检测）全满足才动作；然后初始化网络层、
 *              置 cmd_net 命令位（NMode[4]）、清掉上位机窗口。
 *              这解释了"上位机通讯与联网上传互斥"——谁先起谁把另一方清掉。
 *
 *        调用来源（由 cmd_logicJudge 内联 7 处 + 外部直接调用）：
 *              内联点行 84 / 174 / 286 / 304 / 321 / 340 / 358
 *              外部：callbackInit() 里注册成 valve_netUp 回调
 *                    → 阀门状态变化后自动触发一次上传
 * -------------------------------------------------------------------------- */
void cmd_netUp_EN(void)                                       /* [复原] 行21 */
{                                                             /* 行22 */
    if (rst.mode == MODE_CALIB) return;                       /* [复原] 行23：rst+0x0A == 1 */
    if (rst.netCommTxEn || rst.Prod) return;                  /* [复原] 行24：rst+0x04 / rst+0x15 */

                                                              /* 行25 空行（不产生代码）*/
    NB_CTLInit(upCom.rx_buf);                                 /* [复原] 行26：upCom + 1000 */
    ComStateInit();                                           /* [复原] 行27 */
    rst.enBit.sys_run.cmd_net = 1;                            /* [复原] 行28：sysComm |= 0x10（bit4）*/
    rst.netCommTxEn = true;                                   /* [复原] 行29 */
    Host_Ht_End();                                            /* [复原] 行30 */
    rst.hostStaJudge = 0;                                     /* [复原] 行31 */
    host_Js = 0;                                              /* [复原] 行32 */
}                                                             /* 行34 */

/* -----------------------------------------------------------------------------
 * [复原中] cmd_logicJudge —— 主循环逻辑判断总入口
 *        decl_line 37，正文 **37..376 共 340 行**，0x678 = 1656 B，762 条指令
 *        独立节 .text.cmd_logicJudge 0x0 ~ 0x678（含 2 个常量池 0x308~0x32C / 0x678~0x698）
 *
 *        进度：段1(37~179) ✅ / 段2(180~288) ✅ / 段3(288~344) ✅ / 段4(344~376) ✅
 *        **逐行分析已全部完成**，落成可编译 C 代码是下一步。
 *        逐行还原见 agent_anlyze\src\cmd_logicJudge.todo.md
 *
 *        函数级 static（.bss，共 6 个，声明行来自 DWARF）：
 *          行 42   static _Bool    keyEn;           按键逻辑使能
 *          行 44            uint8_t keyToRun;        是否要跑按键事务
 *          行 102  static uint32_t lcd_time;         LCD 刷新节奏基准（getSecCalc(&lcd_time, 2)）
 *          行 103  static uint8_t  valveCloseTime;   关阀计数（上限 5，每 2s +1）
 *          行 204  static uint16_t timeSva;          10 分钟落盘计时（getMinCalc(&timeSva,10)）
 *          行 269  static _Bool    uploadStagEn;     上传错峰使能
 *          行 270  static uint32_t uploadStagTime;   上传错峰基准秒
 *
 *        内联调用点（DW_TAG_inlined_subroutine 的 call_line）：
 *          行 84 / 174 / 286 / 304 / 321 / 340 / 358  → cmd_netUp_EN()
 *          行 367                                      → flowErr()
 *        其中 286 / 304 / 321 / 340 / 358 是 upload switch 的 5 个分支，
 *        跳转表在 0x2F0（半字表 001F 0102 0063 00B0，基址 0x2F2）：
 *          mode1 → 0x330(源274~288)  mode2 → 0x4F6(源295~307)
 *          mode3 → 0x3B8(源312~323)  mode4 → 0x452(源330~343)
 *          default → 0x586(源349~360)
 *        公共写回 0x57E（uploadMin = v），公共出口 0x5F8（= 内联 flowErr 入口）。
 *        正文止于 0x63C（源 369 行）：add sp,#12; pop {r4,r5,r6,r7,pc}。
 *        另：源 59~72 的上位机窗口开启流程被 **cold split** 到 0x640~0x676，
 *            末尾 b.n 0x6E 跳回热路径（内含 ec800mClose() 与 keyEn = 1）。
 *
 *        函数内基址寄存器（由 0x0 处序言后的首次赋值确定）：
 *          r4 = &rst      r5 = 各配置块指针（noGasCfg/lostVal/freeze/upload，随用随载）
 *          r6 = &rst      r7 = &rrn_t
 *
 *        ★ 段 3/段 4 待下一步逐段复原
 * -------------------------------------------------------------------------- */
#if 0   /* TODO 待复原：cmd_logicJudge（762 条指令） */
void cmd_logicJudge(RunStatus *rs_t)
{
    /* 待反汇编逐条还原 */
}
#endif

/* -----------------------------------------------------------------------------
 * [复原] setValveSt —— 只做一件事：把阀门实时状态写进 rst.valve_status
 *        被 callbackInit() 注册成 drv_valve_st 回调
 * -------------------------------------------------------------------------- */
void setValveSt(uint8_t val)
{
    rst.valve_status = val;                                /* [复原] 行379：rst+0x05 = val */
}

/* -----------------------------------------------------------------------------
 * [复原] coverDet —— 开盖报警
 *        被 callbackInit() 注册成 drv_coverDet 回调，开盖中断里被调用
 * -------------------------------------------------------------------------- */
void coverDet(void)
{
    setState(ZT1_COVER_ALARM);                             /* [复原] 行386：setState(0x4000) = bit14 */
}

/* -----------------------------------------------------------------------------
 * [复原] callbackInit —— 把底层事件全部挂到业务回调上
 *        每一条都被常量池重定位实测确认（raw/sys_run_bin.annotated.txt）
 * -------------------------------------------------------------------------- */
void callbackInit(void)
{
    drv_umu_register_cb(cmd_flowSync_EN);                  /* [复原] 行391：基表收完一帧 → 解析 */
    drv_key_register_cb(cmd_keyRun_EN);                    /* [复原] 行392：按键 → 按键事务 */
    drv_Exec_0x00C5_register_cb(cmd_Prod_paraEn);          /* [复原] 行393：★上位机命令 0xC5 → 进生产检测 */
    drv_valve_st_register_cb(setValveSt);                  /* [复原] 行394 */
    drv_coverDet_cb(coverDet);                             /* [复原] 行395：开盖 → 报警 */
    drv_lcd_refr_register_cb(LcdRefrDlyChk);               /* [复原] 行396：LCD 刷新节拍 */
    drv_valve_netUp_register_cb(cmd_netUp_EN);             /* [复原] 行397：阀门状态变化 → 上传 */
    register_setDate(cmd_SetDate);                         /* [复原] 行398：日期确认 */
    drv_rtc_day_register_cb(cmd_daySave_EN);               /* [复原] 行399：跨天 → 日历史归档 */
    drv_FreeData_register_cb(cmd_errLog_EN);               /* [复原] 行400：冻结数据读完 → 错误日志处理 */
}

/* -----------------------------------------------------------------------------
 * [复原] sp_board_txData —— 把 framBuf 里的待发数据发给基表
 *        framBuf 布局：{bool framEn; bool isIdle; uint8_t txData[100]; uint8_t txLen;}
 *          偏移 0=framEn 1=isIdle 2..101=txData 102=txLen
 * -------------------------------------------------------------------------- */
void sp_board_txData(void)
{
    Umu_TxData(framBuf.txData, framBuf.txLen);             /* [复原] 行406：Umu_TxData(&framBuf+2, framBuf+102) */
}

/* -----------------------------------------------------------------------------
 * [复原] freezeCfgInit —— 冻结参数初始化：按当前时间算出"下一次冻结时刻"
 * -------------------------------------------------------------------------- */
void freezeCfgInit(void)
{
    freeze.freezeCfg.freezeMin = rrn_t.runTime_min;        /* [复原] 行417：freeze+0x05/0x06 = runTime_min(小端) */

/*[行号占位]*/
/*[行号占位]*/
/*[行号占位]*/
    /* [复原] 行421~422：只有 freezeType 是"1(日)"或"2(时)"时才处理 newDay
     *   cmp (freezeType-1) <= 1  → 即 freezeType ∈ {1,2}
     *   v = BcdToHex_Byte(freeze.startTime[0])
     *   if (v <= rst.newDate[2]) v = rst.newDate[2];    ← 取较大值（今天或起始日）
     *   freeze.newDay = v                                                                  */
    if ((uint8_t)(freeze.freezeCfg.freezeType - 1u) <= 1u) {
        uint8_t d = BcdToHex_Byte(freeze.freezeCfg.startTime[0]);
        if (d <= rst.newDate[2]) d = rst.newDate[2];
        freeze.freezeCfg.newDay = d;
    }
/*[行号占位]*/
}

/* -----------------------------------------------------------------------------
 * [复原] uploadCfgInit —— 上传参数初始化：算出"下一次上传时刻"（当天第几分钟）
 *        upload 布局(packed)：0=uploadMode 1..3=uploadTime[3] 4..5=uploadInterval
 *                             6..7=staggerSec 8..9=uploadMin 10=newDay 11..12=crc16
 * -------------------------------------------------------------------------- */
void uploadCfgInit(void)
{
    uint32_t now = rrn_t.runTime_min;

    switch (upload.uploadCfg.uploadMode) {
    case 1: {  /* [复原] 行440~442：按月上传 → 只更新 newDay（和 freezeCfgInit 同逻辑） */
        upload.uploadCfg.uploadMin = now;
        uint8_t d = BcdToHex_Byte(upload.uploadCfg.uploadTime[0]);
        if (d <= rst.newDate[2]) d = rst.newDate[2];
        upload.uploadCfg.newDay = d;
        return;
    }
    case 2: {  /* [复原] 行449：按日上传 → now + uploadInterval(分钟)*60 */
        uint32_t v = now + (uint32_t)upload.uploadCfg.uploadInterval * 60u;
        upload.uploadCfg.uploadMin = v;                    /* 行463 公共出口 */
        return;
    }
    case 3: {  /* [复原] 行453~455：按时上传 → now + uploadInterval，并限制不超过 1410 分钟(23:30) */
        uint32_t v = (uint16_t)(now + upload.uploadCfg.uploadInterval);
        if (v <= now) v = now;                             /* 防溢出回退 */
        if ((v >> 5) <= 44u) {                             /* 44*32 = 1408，即 <=1410 分钟 */
            now = v;
        }
        upload.uploadCfg.uploadMin = now;
        return;
    }
    default:
        return;
    }
}

/* -----------------------------------------------------------------------------
 * [复原] flowErr —— 超声流道故障判断：超过 60 秒没收到基表数据就判故障
 *
 *   机器码逻辑：
 *     tempSec = rrn_t.secCnt;
 *     if (rst.usChanTime == 0) rst.usChanTime = tempSec;      // 首次初始化
 *     if (tempSec < rst.usChanTime) { rst.usChanTime = tempSec; return; }  // 时间倒退，重设基准
 *     if (tempSec - rst.usChanTime < 60) return;              // 还没到 60 秒
 *     setState(ZT1_ULTRA_FAULT);                             // 置超声波计量故障
 *     清 wrkQusm / stdQusm / soundSpeed / ibat / ebat        // 把实时值清零
 * -------------------------------------------------------------------------- */
void flowErr(void)
{
    uint32_t tempSec = rrn_t.secCnt;                       /* [复原] 行548 */

    if (rst.usChanTime == 0) rst.usChanTime = tempSec;     /* [复原] 行549 */
    if (tempSec < rst.usChanTime) {                        /* [复原] 行550 */
        rst.usChanTime = tempSec;
        return;
    }
/*[行号占位]*/
    if (tempSec - rst.usChanTime < 60u) return;            /* [复原] 行552：60 秒窗口 */
/*[行号占位]*/
    setState(ZT1_ULTRA_FAULT);                             /* [复原] 行554：setState(0x10) */
    fst.wrkQusm    = 0;                                    /* [复原] 行555：fst+0x08..0x0B */
    fst.stdQusm    = 0;                                    /* [复原] 行556：fst+0x14..0x17 */
    fst.soundSpeed = 0;                                    /* [复原] 行557：fst+0x18..0x19 */
    fst.ibat       = 0;                                    /* [复原] 行558：fst+0x1E..0x1F */
    fst.ebat       = 0;                                    /* [复原] 行559：fst+0x20..0x21 */
/*[行号占位]*/
/*[行号占位]*/
/*[行号占位]*/
/*[行号占位]*/
/*[行号占位]*/
/*[行号占位]*/
}

/* -----------------------------------------------------------------------------
 * [复原] ChkFlowFault —— 流量类故障的分钟级判定（大流量 / 小流量 / 阀门直通）
 *        decl_line 467，137 条指令
 *
 * 三个计时器各自独立的模式完全一样：
 *   条件成立 → 若已超过 60 秒则"记时间戳 + 置故障位"；条件不成立 → 时间戳跟随刷新
 *   （用 secCnt 差值做 60 秒窗口，没有调用 getSecCalc，是内联展开的）
 *
 * 实测阈值与故障位：
 *   highFlow.maxFlow   （uint32，0.01L/h）大流量阈值
 *   1000               （＝10.00 L/h）"有流量"的最低判据（噪声门限）
 *   lowFlow.lowFlowVal （uint32，0.01L/h）小流量阈值
 *   setState(0x0002) → ZT1_BIG_FLOW      大流量关阀
 *   setState(0x0200) → ZT1_SMALL_FLOW    小流量故障
 *   setState(0x2000) → ZT1_VALVE_FAULT   阀门故障（阀门关着还有流量＝直通）
 * -------------------------------------------------------------------------- */
void ChkFlowFault(void)
{
/*[行号占位]*/

    /* ---------- ① 大流量：瞬时流量持续超过 maxFlow 达 60 秒 ---------- */
    if (highFlow.highFlowCfg.closeEn == 1u) {                 /* [复原] 行470：highFlow+4 == 1 */
/*[行号占位]*/
        static uint32_t highFlowTime;                         /* [复原] 行472：DWARF decl_line 472 */
        if (fst.stdQusm <= highFlow.highFlowCfg.maxFlow) {    /* [复原] 行473：bls → 行475 */
/*[行号占位]*/
            highFlowTime = rrn_t.secCnt;                      /* [复原] 行475：未超限 → 时间戳跟随 */
/*[行号占位]*/
/*[行号占位]*/
        } else {                                             /* [复原] 行477 */
            /* [复原] 行478：时间戳倒退（比如秒计数回绕）就重新记基准 */
            if (rrn_t.secCnt < highFlowTime) {
                highFlowTime = rrn_t.secCnt;
            }
            /* [复原] 行480：与基准相差 ≥ 60 秒 */
            else if (rrn_t.secCnt - highFlowTime >= 60u) {
/*[行号占位]*/
                highFlowTime = rrn_t.secCnt;                  /* [复原] 行482 */
                setState(ZT1_BIG_FLOW);                       /* [复原] 行483：setState(0x0002) */
/*[行号占位]*/
            }
        }
    }
/*[行号占位]*/
/*[行号占位]*/
/*[行号占位]*/
/*[行号占位]*/

    /* ---------- ② 小流量：有流量（>10.00L/h）但低于 lowFlowVal 达 60 秒 ---------- */
    if (lowFlow.lowFlowCfg.closeEn == 1u) {                   /* [复原] 行493：lowFlow+4 == 1 */
/*[行号占位]*/
        static uint32_t lowFlowTime;                          /* [复原] 行495：DWARF decl_line 495 */
        if (fst.stdQusm > 1000u &&                             /* [复原] 行496：cmp 立即数 1000（10.00L/h） */
            fst.stdQusm < lowFlow.lowFlowCfg.lowFlowVal) {     /* [复原] 行496：cmp 与 lowFlow[0..3] */
/*[行号占位]*/
            if (rrn_t.secCnt < lowFlowTime) {                  /* [复原] 行498 */
                lowFlowTime = rrn_t.secCnt;
            }
            else if (rrn_t.secCnt - lowFlowTime >= 60u) {      /* [复原] 行500 */
/*[行号占位]*/
                lowFlowTime = rrn_t.secCnt;                    /* [复原] 行502 */
                setState(ZT1_SMALL_FLOW);                      /* [复原] 行503：setState(0x0200) */
            }
/*[行号占位]*/                                              /* [复原] 行504 之后是本块出口 */
/*[行号占位]*/
/*[行号占位]*/
/*[行号占位]*/
/*[行号占位]*/
/*[行号占位]*/
/*[行号占位]*/
/*[行号占位]*/
/*[行号占位]*/
        } else {
            lowFlowTime = rrn_t.secCnt;                        /* [复原] 行513：不满足 → 时间戳跟随 */
        }
    }
/*[行号占位]*/
/*[行号占位]*/
/*[行号占位]*/
        static uint32_t vlv_bypass_time;                      /* [复原] 行517：DWARF decl_line 517 */

    /* ---------- ③ 阀门直通：阀门状态是"关阀"(0x22 普通 / 0x33 权限)，但仍有流量 ---------- */
    /* [复原] 行518：只认 0x22 和 0x33 两种关阀状态 */
    if (valveSt.valveState.valve_state == 0x33 ||
        valveSt.valveState.valve_state == 0x22) {
        if (fst.stdQusm > 1000u) {                             /* [复原] 行520：有流量（>10.00L/h） */
/*[行号占位]*/
            if (rrn_t.secCnt < vlv_bypass_time) {              /* [复原] 行522 */
                vlv_bypass_time = rrn_t.secCnt;
            }
            else if (rrn_t.secCnt - vlv_bypass_time >= 60u) {  /* [复原] 行524 */
/*[行号占位]*/
                vlv_bypass_time = rrn_t.secCnt;                /* [复原] 行526 */
                setState(ZT1_VALVE_FAULT);                     /* [复原] 行527：setState(0x2000) */
            }
/*[行号占位]*/
        } else {
            vlv_bypass_time = rrn_t.secCnt;                    /* [复原] 行541：没流量 → 时间戳跟随 */
        }
    } else {
        vlv_bypass_time = rrn_t.secCnt;                        /* [复原] 行541：阀门不是关阀态 → 时间戳跟随 */
    }
/*[行号占位]*/
}

/* =============================================================================
 * 复原说明
 * -----------------------------------------------------------------------------
 * 【本次新确认的硬事实】（之前只是推测，现在由重定位实证）
 *
 * 1) 上位机命令码 0xC5 的回调 = cmd_Prod_paraEn
 *      callbackInit 行393：drv_Exec_0x00C5_register_cb(cmd_Prod_paraEn)
 *      → 这就是"生产检测模式"的唯一入口，已确认。
 *
 * 2) LCD 刷新节拍回调 = LcdRefrDlyChk（不是 lcd_code_play，之前注释写错了）
 *      行396：drv_lcd_refr_register_cb(LcdRefrDlyChk)
 *
 * 3) 跨天中断 → cmd_daySave_EN（日历史归档）
 *      行399：drv_rtc_day_register_cb(cmd_daySave_EN)
 *
 * 4) 冻结数据读取完毕 → cmd_errLog_EN（不是 cmd_frozenSave_EN）
 *      行400：drv_FreeData_register_cb(cmd_errLog_EN)
 *
 * 5) 阀门状态变化 → cmd_netUp_EN（自动触发一次上传）
 *      行397：drv_valve_netUp_register_cb(cmd_netUp_EN)
 *
 * 6) 超声波计量故障判据：rrn_t.secCnt 与 rst.usChanTime 相差 ≥ 60 秒
 *      判故障后把 wrkQusm/stdQusm/soundSpeed/ibat/ebat 全部清 0
 *      → 这也解释了为什么基表一断线，LCD 上的 bat1/bat2 会立刻变成 000！
 *
 * 【置信度】
 *   cmd_netUp_EN / setValveSt / coverDet / callbackInit / sp_board_txData  → 接近 100%
 *     （指令少、逻辑直达、每一条都有行号 + 重定位佐证）
 *   freezeCfgInit / uploadCfgInit / flowErr → 90% 左右
 *     （uploadCfgInit 的 switch 被 -O1 展开成跳转表，case 归属靠行号判定；
 *       flowErr 的"时间倒退"分支语义明确但原写法可能不同）
 * ==========================================================================*/
