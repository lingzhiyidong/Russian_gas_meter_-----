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
 *   待复原：cmd_logicJudge(37, 762 条指令 / 源码约 523 行)   ← 主循环核心
 *           ChkFlowFault(467, 137 条指令)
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
 * [复原] cmd_netUp_EN —— 请求跑一轮联网上传
 *        机器码：if (rst.mode==MODE_CALIB) return;
 *                if (rst.netCommTxEn || rst.Prod) return;
 *                NB_CTLInit(upCom.rx_buf);  ComStateInit();
 *                rst.enBit.sys_run.cmd_net = 1;  rst.netCommTxEn = true;
 *                Host_Ht_End();  rst.hostStaJudge = 0;  host_Js = 0;
 *
 *        注意：这个函数被 callbackInit() 注册成 valve_netUp 回调，
 *              所以阀门状态变化后会自动触发一次上传。
 * -------------------------------------------------------------------------- */
void cmd_netUp_EN(void)
{
    if (rst.mode == MODE_CALIB) return;                    /* [复原] 行23：rst+0x0A == 1 */
    if (rst.netCommTxEn || rst.Prod) return;               /* [复原] 行24：rst+0x04 / rst+0x15 */

/*[行号占位]*/
    NB_CTLInit(upCom.rx_buf);                              /* [复原] 行26：upCom + 1000 */
    ComStateInit();                                        /* [复原] 行27 */
    rst.enBit.sys_run.cmd_net = 1;                         /* [复原] 行28：sysComm |= 0x10（bit4） */
    rst.netCommTxEn = true;                                /* [复原] 行29 */
    Host_Ht_End();                                         /* [复原] 行30 */
    rst.hostStaJudge = 0;                                  /* [复原] 行31 */
    host_Js = 0;                                           /* [复原] 行32 */
/*[行号占位]*/
}

/* -----------------------------------------------------------------------------
 * [复原] cmd_logicJudge —— 主循环逻辑判断总入口
 *        decl_line 37，正文约 523 行（37..559），762 条指令 —— **待复原**
 *
 *        已知内部结构（来自 DWARF 的 static 局部变量声明行 + inlined_call 行）：
 *          行 42   static _Bool    keyEn;           按键逻辑使能
 *          行 43            uint8_t keyTime;         getKeyFlag() 的输出
 *          行 44            uint8_t keyToRun;        是否要跑按键事务
 *          行 102  static uint32_t lcd_time;         LCD 刷新节奏基准（getSecCalc(&lcd_time, 2)）
 *          行 103  static uint8_t  valveCloseTime;   关阀计数（上限 5）
 *          行 204  static uint16_t timeSva;         时间保存
 *          行 269  static _Bool    uploadStagEn;     上传错峰使能
 *          行 270  static uint32_t uploadStagTime;   上传错峰计时
 *        内联调用点（DW_TAG_inlined_subroutine 的 call_line）：
 *          行 84 / 174 / 286 / 304 / 321 / 340 / 358  → 同一个内联函数
 *          行 367                                     → 另一个内联函数
 *
 *        ★ 待下一步逐段复原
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
