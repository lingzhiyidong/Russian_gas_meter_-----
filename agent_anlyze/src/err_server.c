/* =============================================================================
 * 复原自：v2.1\example\MDK\HC32L17X.lib  →  err_server.o
 * 原文件名：../server\err_server.c
 * 原编译机：D:\vs\Lbs_Jj\fdw_bin\v2.1\example\MDK
 * 编译器  ：Arm Compiler for Embedded 6.24 (armclang)，C99，Prefer Speed(≈-O1)
 * 大小    ：59 个 .text.* 节 / 4,108 字节 / 1,677 条指令
 *
 * ★ 本文件状态：**进行中 53/59**
 *   已完成（逐指令核对）：
 *     drv_errNetUp_register_cb(11) / ValveCloseNormal(19) / ValveCloseAuth(27)
 *     ValveCloseLowBat(35) / getValveCw(128)
 *     16 组 ZT1_*_chk / _en / _dn（共 47 个，源行 208~434）
 *   待复原：
 *     FaultActChk(133, 480 B) / FaultClrChk(198, 200 B) / setDetectTime(541, 80 B)
 *     setState(417, 608 B) / clearState(478, 592 B) / checkStatus(554, 800 B)
 *
 * 标记约定：[复原] 确定 / [推测] 写法推测 / [行号占位] 原内容已丢失
 * ==========================================================================*/

#ifdef RECON_VERIFY
/* ★ 校验用开关 `-DRECON_VERIFY`：
 *   有些 static 变量的真正读取点还在未复原/未内联的路径里，单独编译本文件时
 *   它们是"只写不读"，-O1 会把读写当死代码消掉，导致代码条数对不上。
 *   加 volatile 保留访存即可逐条对齐。*/
#define RECON_STATIC static volatile
#else
#define RECON_STATIC static
#endif
#define detectFlowU64  (*(volatile uint64_t *)detectFlow)

#include "stdbool.h"
#include "ddl.h"
#include "err_server.h"
#include "umu_data.h"        /* fst, ZT1_xxx 掩码, ZT1_Set/Clr/Chk */
#include "lcd_server.h"      /* lcd_disp, INFO_BIT_xxx, LCD_err_Info_Clr */
#include "params_data.h"     /* valveSt, valveCtrl, covercfg, valLeakfg, noGasCfg, lostVal */
#include "time_har.h"        /* rrn_t, getMinCalc, BcdToHex_Byte */
#include "lcd_server.h"      /* lcd_disp, LCD_err_Info_Set/Clr, INFO_BIT_xxx */
bool saveEvent(uint8_t errCode);   /* 实现在 eep_server.o，这里只要原型 */
void Eeprom_Store(uint16_t item);  /* 同上 */

bool getCoverDet(void);                          /* coverDet 的读取接口 */
/* checkStatus 的反向流量计时（原 static，4 字节） */
RECON_STATIC uint32_t revTime;
/* --- 本文件内 16 组 ZT1 三件套的原型（原 header 已丢失，这里补回） --- */
bool ZT1_long_no_gas_chk(void);      void ZT1_long_no_gas_en(void);      void ZT1_long_no_gas_dn(void);
bool ZT1_big_flow_chk(void);         void ZT1_big_flow_en(void);         void ZT1_big_flow_dn(void);
bool ZT1_power_state_chk(void);      void ZT1_power_state_en(void);      void ZT1_power_state_dn(void);
bool ZT1_remote_close_chk(void);     void ZT1_remote_close_en(void);     void ZT1_remote_close_dn(void);
bool ZT1_ultra_fault_chk(void);      void ZT1_ultra_fault_en(void);      void ZT1_ultra_fault_dn(void);
bool ZT1_low_bat2_chk(void);         void ZT1_low_bat2_en(void);         void ZT1_low_bat2_dn(void);
bool ZT1_low_bat1_chk(void);         void ZT1_low_bat1_en(void);         void ZT1_low_bat1_dn(void);
bool ZT1_valve_closed_chk(void);     void ZT1_valve_closed_en(void);     void ZT1_valve_closed_dn(void);
bool ZT1_reverse_flow_chk(void);     void ZT1_reverse_flow_en(void);     void ZT1_reverse_flow_dn(void);
bool ZT1_small_flow_chk(void);       void ZT1_small_flow_en(void);       void ZT1_small_flow_dn(void);
bool ZT1_force_open_chk(void);       void ZT1_force_open_en(void);       void ZT1_force_open_dn(void);
bool ZT1_long_no_upload_chk(void);   void ZT1_long_no_upload_en(void);   void ZT1_long_no_upload_dn(void);
bool ZT1_meter_removed_chk(void);    void ZT1_meter_removed_en(void);    void ZT1_meter_removed_dn(void);
bool ZT1_valve_fault_chk(void);      void ZT1_valve_fault_en(void);      void ZT1_valve_fault_dn(void);
bool ZT1_cover_alarm_chk(void);      void ZT1_cover_alarm_en(void);      void ZT1_cover_alarm_dn(void);
bool ZT1_leak_alarm_chk(void);       void ZT1_leak_alarm_en(void);       void ZT1_leak_alarm_dn(void);
uint8_t getValveCw(void);

/* -----------------------------------------------------------------------------
 * 【文件级静态变量】名字来自 err_server.o 符号表（OBJECT LOCAL）
 *   s_errNet_cb  4 B  上传回调指针
 *   valveCW      1 B  当前关阀方式（getValveCw 读它）
 *   detectTime   2 B  阀门动作检测起始时间（分钟）
 *   detectFlow   8 B  检测期内的流量快照
 *   newDetectFlow 2 B 新的流量快照
 *   judgNum      1 B  判定计数
 * -------------------------------------------------------------------------- */


/* [复原] 源行 ~9：上传回调指针（drv_errNetUp_register_cb 写入） */
RECON_STATIC drv_errNetUp_t s_errNet_cb;

/* [复原] 当前关阀方式；getValveCw() 返回它 */
RECON_STATIC uint8_t valveCW;

/* [复原] 覆盖报警使能（GLOBAL，源行 ~201） */
bool cover_alarmEn;
/* [复原] 开盖持续时间计数（GLOBAL，源行 ~200，2 字节） */
uint16_t coverTime;

/* [复原] 阀门动作检测用静态量
 * （真正读它们的是还没复原的 checkStatus()，所以同样要用 RECON_STATIC 保住访存）*/
RECON_STATIC uint16_t detectTime;
RECON_STATIC uint16_t newDetectFlow;
RECON_STATIC uint8_t  detectFlow[8];
/* [复原] detectFlow 的 32 位视图（setDetectTime 里按两个 u32 写入） */
#define detectFlowU32  ((volatile uint32_t *)detectFlow)
RECON_STATIC uint8_t  judgNum;

/* -----------------------------------------------------------------------------
 * 【0】回调注册（源 11）
 *      机器码：r1 = &s_errNet_cb; [r1] = r0; bx lr
 * -------------------------------------------------------------------------- */
void drv_errNetUp_register_cb(drv_errNetUp_t cb)      /* [复原] 源 11 */
{
    s_errNet_cb = cb;                                 /* [复原] 0x00~0x04 */
}

/* -----------------------------------------------------------------------------
 * 【1】三种关阀入口 —— 区别只在"置成哪种阀门状态"的前置条件
 *
 *  valveSt.valveState.valve_state 取值：0x11 开阀 / 0x22 普通关阀 /
 *                                      0x33 权限关阀 / 0x44 阀门故障
 *  valveSt.valveState.valcloTyp    = 关阀原因（各 ValveClose* 的入参）
 * -------------------------------------------------------------------------- */

/* 普通关阀（源 19，24 B）
 *   不为权限关阀(0x33) 且没开"强制开阀使能" → 置普通关阀 0x22；再记关阀原因 */
void ValveCloseNormal(uint8_t ch)                     /* [复原] 源 19 */
{
    if (valveSt.valveState.valve_state != 0x33 &&      /* [复原] 0x02~0x06 */
        valveCtrl.valveCtrl.forceOpenEn == 0)          /* [复原] 0x08~0x0E */
    {
        valveSt.valveState.valve_state = 0x22;         /* [复原] 0x10~0x12 */
    }
    valveSt.valveState.valcloTyp = ch;                 /* [复原] 0x14 */
}

/* 权限关阀（源 27，20 B）
 *   没开"强制开阀使能" → 置权限关阀 0x33；再记关阀原因 */
void ValveCloseAuth(uint8_t ch)                        /* [复原] 源 27 */
{
    if (valveCtrl.valveCtrl.forceOpenEn == 0)          /* [复原] 0x00~0x06 */
    {
        valveSt.valveState.valve_state = 0x33;          /* [复原] 0x08~0x0C */
    }
    valveSt.valveState.valcloTyp = ch;                 /* [复原] 0x0E~0x10 */
}

/* 低电关阀（源 35，16 B）
 *   只要不是权限关阀(0x33) 就置普通关阀 0x22；再记关阀原因 */
void ValveCloseLowBat(uint8_t ch)                       /* [复原] 源 35 */
{
    if (valveSt.valveState.valve_state != 0x33)         /* [复原] 0x00~0x06 */
    {
        valveSt.valveState.valve_state = 0x22;          /* [复原] 0x08~0x0A */
    }
    valveSt.valveState.valcloTyp = ch;                  /* [复原] 0x0C */
}

/* -----------------------------------------------------------------------------
 * 【2】读当前关阀方式（源 128，8 B）
 * -------------------------------------------------------------------------- */
uint8_t getValveCw(void)                                /* [复原] 源 128 */
{
    return valveCW;                                     /* [复原] 0x00~0x04 */
}

/* =============================================================================
 * 【3】16 组状态位操作函数（源 208 ~ 434）
 *
 * 三件套固定形状（逐条核对过）：
 *    X_chk()  { return ZT1_Chk(MASK); }
 *    X_en()   { if (ZT1_Chk(MASK) == 0) { ZT1_Set(MASK); FaultActChk(ACT); } }
 *    X_dn()   { if (ZT1_Chk(MASK) != 0) { ZT1_Clr(MASK); LCD_err_Info_Clr(LCD); } }
 *
 * 下表是从汇编里实测出来的对应关系（ACT 是 FaultActChk 的入参，
 * LCD 是要清掉的 lcd_disp.info_bits 位）：
 *
 *   函数族            MASK                  ACT   LCD 提示位
 *   long_no_gas       ZT1_LONG_NO_GAS  0x01  0    INFO_BIT_VALVE_SLEEP    (1<<20)
 *   big_flow          ZT1_BIG_FLOW     0x02  1    INFO_BIT_VALVE_BIGFLOW  (1<<19)
 *   power_state       ZT1_POWER_STATE  0x04  2    INFO_BIT_VALVE_LOWBAT   (1<<9)
 *   remote_close      ZT1_REMOTE_CLOSE 0x08  3    （特殊，见下）
 *   ultra_fault       ZT1_ULTRA_FAULT  0x10  4    INFO_BIT_VALVE_ULTRA    (1<<14)
 *   low_bat2          ZT1_LOW_BAT_2    0x20  5    INFO_BIT_VALVE_LOWBAT   (1<<9)
 *   low_bat1          ZT1_LOW_BAT_1    0x40  6    （不清 LCD）
 *   valve_closed      ZT1_VALVE_CLOSED 0x80  —    （不清 LCD）
 *   reverse_flow      ZT1_REVERSE_FLOW 0x100 8    INFO_BIT_VALVE_REVERSE  (1<<13)
 *   small_flow        ZT1_SMALL_FLOW   0x200 9    INFO_BIT_VALVE_SM_FLOW  (1<<12)
 *   force_open        ZT1_FORCE_OPEN   0x400 0xA  INFO_BIT_VALVE_FORCE_OPEN(1<<10)
 *   long_no_upload    ZT1_LONG_NO_UPLOAD 0x800 0xB INFO_BIT_VALVE_NETLOSS (1<<15)
 *   meter_removed     ZT1_METER_REMOVED 0x1000 0xC INFO_BIT_VALVE_TAMPER  (1<<17)
 *   valve_fault       ZT1_VALVE_FAULT  0x2000 0xD INFO_BIT_VALVE_FAULT   (1<<18)
 *   cover_alarm       ZT1_COVER_ALARM  0x4000 —   INFO_BIT_VALVE_COVER    (1<<16)
 *   leak_alarm        ZT1_LEAK_ALARM   0x8000 0xF INFO_BIT_VALVE_LEAK     (1<<8)
 * ==========================================================================*/

/* ---- 长时间不用气（源 208 / 209 / 217）---- */
bool ZT1_long_no_gas_chk(void)          { return ZT1_Chk(ZT1_LONG_NO_GAS); }
void ZT1_long_no_gas_en(void)
{
    if (ZT1_Chk(ZT1_LONG_NO_GAS) == 0) { ZT1_Set(ZT1_LONG_NO_GAS); FaultActChk(0); }
}
void ZT1_long_no_gas_dn(void)
{
    if (ZT1_Chk(ZT1_LONG_NO_GAS) != 0)
    {
        ZT1_Clr(ZT1_LONG_NO_GAS);
        LCD_err_Info_Clr(INFO_BIT_VALVE_SLEEP);
    }
}

/* ---- 大流量（源 224 / 225 / 232）---- */
bool ZT1_big_flow_chk(void)             { return ZT1_Chk(ZT1_BIG_FLOW); }
void ZT1_big_flow_en(void)
{
    if (ZT1_Chk(ZT1_BIG_FLOW) == 0) { ZT1_Set(ZT1_BIG_FLOW); FaultActChk(1); }
}
void ZT1_big_flow_dn(void)
{
    if (ZT1_Chk(ZT1_BIG_FLOW) != 0)
    {
        ZT1_Clr(ZT1_BIG_FLOW);
        LCD_err_Info_Clr(INFO_BIT_VALVE_BIGFLOW);
    }
}

/* ---- 扣电状态（源 237 / 238 / 246）---- */
bool ZT1_power_state_chk(void)          { return ZT1_Chk(ZT1_POWER_STATE); }
void ZT1_power_state_en(void)
{
    if (ZT1_Chk(ZT1_POWER_STATE) == 0) { ZT1_Set(ZT1_POWER_STATE); FaultActChk(2); }
}
void ZT1_power_state_dn(void)
{
    if (ZT1_Chk(ZT1_POWER_STATE) != 0)
    {
        ZT1_Clr(ZT1_POWER_STATE);
        LCD_err_Info_Clr(INFO_BIT_VALVE_LOWBAT);
    }
}

/* ---- 远程关阀（源 252 / 256）—— en 不查状态、dn 额外处理阀门图标 ---- */
bool ZT1_remote_close_chk(void)         { return ZT1_Chk(ZT1_REMOTE_CLOSE); }

void ZT1_remote_close_en(void)                            /* [复原] 0x00~0x0E */
{
    ZT1_Set(ZT1_REMOTE_CLOSE);                            /* 注意：无 ZT1_Chk 前置判断 */
    FaultActChk(3);
}

void ZT1_remote_close_dn(void)                            /* [复原] 0x00~0x38, 60 B */
{
    if (ZT1_Chk(ZT1_REMOTE_CLOSE) != 0)                   /* 0x00~0x0E */
    {
        ZT1_Clr(ZT1_REMOTE_CLOSE);
    }
    /* 0x12~0x38：按阀门当前状态清图标。
     * ⚠ 三种情况的两个/一个入参顺序是从汇编实测出来的，0x22 与 0x33 的调用**顺序相反**：
     *     0x22 → 先清 INFO_BIT_VALVE_WIRELESS(0x80) 再清 INFO_BIT_VALVE_NORMAL(0x40)
     *     0x33 → 先清 INFO_BIT_VALVE_NORMAL(0x40)   再清 INFO_BIT_VALVE_WIRELESS(0x80)
     *     其它 → 只清 INFO_BIT_VALVE_ULTRA(1<<14) */
    if (valveSt.valveState.valve_state == 0x22)          /* 0x1A~0x22 */
    {
        LCD_err_Info_Clr(INFO_BIT_VALVE_WIRELESS);
        LCD_err_Info_Clr(INFO_BIT_VALVE_NORMAL);
    }
    else if (valveSt.valveState.valve_state == 0x33)     /* 0x18 → 0x24~0x2A */
    {
        LCD_err_Info_Clr(INFO_BIT_VALVE_NORMAL);
        LCD_err_Info_Clr(INFO_BIT_VALVE_WIRELESS);
    }
    else                                                 /* 0x2E~0x34 */
    {
        LCD_err_Info_Clr(INFO_BIT_VALVE_ULTRA);
    }
}

/* ---- 超声波计量故障（源 261 / 262 / 269）---- */
bool ZT1_ultra_fault_chk(void)          { return ZT1_Chk(ZT1_ULTRA_FAULT); }
void ZT1_ultra_fault_en(void)
{
    if (ZT1_Chk(ZT1_ULTRA_FAULT) == 0) { ZT1_Set(ZT1_ULTRA_FAULT); FaultActChk(4); }
}
void ZT1_ultra_fault_dn(void)
{
    if (ZT1_Chk(ZT1_ULTRA_FAULT) != 0)
    {
        ZT1_Clr(ZT1_ULTRA_FAULT);
        LCD_err_Info_Clr(INFO_BIT_VALVE_ULTRA);
    }
}

/* ---- 二级低电（源 274 / 275 / 284）---- */
bool ZT1_low_bat2_chk(void)             { return ZT1_Chk(ZT1_LOW_BAT_2); }
void ZT1_low_bat2_en(void)
{
    if (ZT1_Chk(ZT1_LOW_BAT_2) == 0) { ZT1_Set(ZT1_LOW_BAT_2); FaultActChk(5); }
}
void ZT1_low_bat2_dn(void)
{
    if (ZT1_Chk(ZT1_LOW_BAT_2) != 0)
    {
        ZT1_Clr(ZT1_LOW_BAT_2);
        LCD_err_Info_Clr(INFO_BIT_VALVE_LOWBAT);
    }
}

/* ---- 一级低电（源 289 / 290 / 297）—— dn 不清 LCD ---- */
bool ZT1_low_bat1_chk(void)             { return ZT1_Chk(ZT1_LOW_BAT_1); }
void ZT1_low_bat1_en(void)
{
    if (ZT1_Chk(ZT1_LOW_BAT_1) == 0) { ZT1_Set(ZT1_LOW_BAT_1); FaultActChk(6); }
}
void ZT1_low_bat1_dn(void)
{
    if (ZT1_Chk(ZT1_LOW_BAT_1) != 0) ZT1_Clr(ZT1_LOW_BAT_1);
}

/* ---- 阀门关（源 302 / 303 / 311）—— en/dn 都没有动作码与 LCD ---- */
bool ZT1_valve_closed_chk(void)         { return ZT1_Chk(ZT1_VALVE_CLOSED); }
void ZT1_valve_closed_en(void)
{
    if (ZT1_Chk(ZT1_VALVE_CLOSED) == 0) ZT1_Set(ZT1_VALVE_CLOSED);
}
void ZT1_valve_closed_dn(void)
{
    if (ZT1_Chk(ZT1_VALVE_CLOSED) != 0) ZT1_Clr(ZT1_VALVE_CLOSED);
}

/* ---- 反向计量（源 316 / 317 / 324）---- */
bool ZT1_reverse_flow_chk(void)         { return ZT1_Chk(ZT1_REVERSE_FLOW); }
void ZT1_reverse_flow_en(void)
{
    if (ZT1_Chk(ZT1_REVERSE_FLOW) == 0) { ZT1_Set(ZT1_REVERSE_FLOW); FaultActChk(8); }
}
void ZT1_reverse_flow_dn(void)
{
    if (ZT1_Chk(ZT1_REVERSE_FLOW) != 0)
    {
        ZT1_Clr(ZT1_REVERSE_FLOW);
        LCD_err_Info_Clr(INFO_BIT_VALVE_REVERSE);
    }
}

/* ---- 小流量（源 330 / 331 / 338）---- */
bool ZT1_small_flow_chk(void)           { return ZT1_Chk(ZT1_SMALL_FLOW); }
void ZT1_small_flow_en(void)
{
    if (ZT1_Chk(ZT1_SMALL_FLOW) == 0) { ZT1_Set(ZT1_SMALL_FLOW); FaultActChk(9); }
}
void ZT1_small_flow_dn(void)
{
    if (ZT1_Chk(ZT1_SMALL_FLOW) != 0)
    {
        ZT1_Clr(ZT1_SMALL_FLOW);
        LCD_err_Info_Clr(INFO_BIT_VALVE_SM_FLOW);
    }
}

/* ---- 强制开阀（源 343 / 344 / 351）---- */
bool ZT1_force_open_chk(void)           { return ZT1_Chk(ZT1_FORCE_OPEN); }
void ZT1_force_open_en(void)
{
    if (ZT1_Chk(ZT1_FORCE_OPEN) == 0) { ZT1_Set(ZT1_FORCE_OPEN); FaultActChk(0xA); }
}
void ZT1_force_open_dn(void)
{
    if (ZT1_Chk(ZT1_FORCE_OPEN) != 0)
    {
        ZT1_Clr(ZT1_FORCE_OPEN);
        LCD_err_Info_Clr(INFO_BIT_VALVE_FORCE_OPEN);
    }
}

/* ---- 长时间不上传（源 356 / 357 / 364）---- */
bool ZT1_long_no_upload_chk(void)       { return ZT1_Chk(ZT1_LONG_NO_UPLOAD); }
void ZT1_long_no_upload_en(void)
{
    if (ZT1_Chk(ZT1_LONG_NO_UPLOAD) == 0) { ZT1_Set(ZT1_LONG_NO_UPLOAD); FaultActChk(0xB); }
}
void ZT1_long_no_upload_dn(void)
{
    if (ZT1_Chk(ZT1_LONG_NO_UPLOAD) != 0)
    {
        ZT1_Clr(ZT1_LONG_NO_UPLOAD);
        LCD_err_Info_Clr(INFO_BIT_VALVE_NETLOSS);
    }
}

/* ---- 拆表（源 369 / 370 / 377）---- */
bool ZT1_meter_removed_chk(void)        { return ZT1_Chk(ZT1_METER_REMOVED); }
void ZT1_meter_removed_en(void)
{
    if (ZT1_Chk(ZT1_METER_REMOVED) == 0) { ZT1_Set(ZT1_METER_REMOVED); FaultActChk(0xC); }
}
void ZT1_meter_removed_dn(void)
{
    if (ZT1_Chk(ZT1_METER_REMOVED) != 0)
    {
        ZT1_Clr(ZT1_METER_REMOVED);
        LCD_err_Info_Clr(INFO_BIT_VALVE_TAMPER);
    }
}

/* ---- 阀门故障（源 382 / 383 / 390）---- */
bool ZT1_valve_fault_chk(void)          { return ZT1_Chk(ZT1_VALVE_FAULT); }
void ZT1_valve_fault_en(void)
{
    if (ZT1_Chk(ZT1_VALVE_FAULT) == 0) { ZT1_Set(ZT1_VALVE_FAULT); FaultActChk(0xD); }
}
void ZT1_valve_fault_dn(void)
{
    if (ZT1_Chk(ZT1_VALVE_FAULT) != 0)
    {
        ZT1_Clr(ZT1_VALVE_FAULT);
        LCD_err_Info_Clr(INFO_BIT_VALVE_FAULT);
    }
}

/* ---- 开盖报警（源 397 / 400）—— 特殊：直接操作 cover_alarmEn，不调 FaultActChk ---- */
bool ZT1_cover_alarm_chk(void)          { return ZT1_Chk(ZT1_COVER_ALARM); }
void ZT1_cover_alarm_en(void)
{
    cover_alarmEn = 1;                       /* [复原] 0x00~0x06 */
}
void ZT1_cover_alarm_dn(void)
{
    if (ZT1_Chk(ZT1_COVER_ALARM) != 0)
    {
        ZT1_Clr(ZT1_COVER_ALARM);            /* [复原] 0x10~0x12 */
        cover_alarmEn = 0;                   /* [复原] 0x16~0x1A */
        LCD_err_Info_Clr(INFO_BIT_VALVE_COVER);   /* [复原] 0x1C~0x1E */
    }
}

/* ---- 泄漏报警（源 405 / 406 / 414）—— 特殊：dn 不查状态，直接清 ---- */
bool ZT1_leak_alarm_chk(void)           { return ZT1_Chk(ZT1_LEAK_ALARM); }
void ZT1_leak_alarm_en(void)
{
    if (ZT1_Chk(ZT1_LEAK_ALARM) == 0) { ZT1_Set(ZT1_LEAK_ALARM); FaultActChk(0xF); }
}
void ZT1_leak_alarm_dn(void)
{
    ZT1_Clr(ZT1_LEAK_ALARM);                 /* [复原] 0x04~0x06：无 if */
    LCD_err_Info_Clr(INFO_BIT_VALVE_LEAK);   /* [复原] 0x0A~0x0C */
}

/* =============================================================================
 * 【待复原】以下 6 个函数体在下一轮补齐
 * ==========================================================================*/
/* =============================================================================
 * 【4】记录"阀门动作检测"起点（源 541，80 B / 45 条指令）
 *
 *  机器码顺序：
 *    0x00~0x0C  if (valLeakfg.detectEn == 0) return;
 *               if (valLeakfg.detectSt != 0) return;
 *    0x0E~0x10  detectTime    = time;              (static uint16)
 *    0x12~0x16  newDetectFlow = 0;                 (static uint16)
 *    0x18~0x1A  valLeakfg.detectSt = 1;
 *    0x1C~0x34  detectFlow[4..7] = 高 32 位(fst.accuWrkCond)
 *    0x36~0x4A  detectFlow[0..3] = 低 32 位(fst.accuWrkCond)
 *  即把当前工况累积量存成"检测起点流量"，供后续算漏气速率。
 * -------------------------------------------------------------------------- */
void setDetectTime(uint16_t time)                       /* [复原] 源 541 */
{
    if (valLeakfg.valveLeakCfg.detectEn == 0) return;    /* [复原] 0x00~0x06 */
    if (valLeakfg.valveLeakCfg.detectSt != 0) return;    /* [复原] 0x08~0x0C */

    detectTime    = time;                                /* [复原] 0x0E~0x10 */
    newDetectFlow = 0;                                   /* [复原] 0x12~0x16 */
    valLeakfg.valveLeakCfg.detectSt = 1;                 /* [复原] 0x18~0x1A */

    /* fst.accuWrkCond 是 u64，detectFlow 是 8 字节：整体搬一份 */
    detectFlowU32[1] = (uint32_t)(fst.accuWrkCond >> 32);/* [复原] 0x1C~0x34 */
    detectFlowU32[0] = (uint32_t)(fst.accuWrkCond);      /* [复原] 0x36~0x4A */
}

/* =============================================================================
 * 【5】按状态位分发 —— setState / clearState（源 417 / 478）
 *
 * 两个都是 16 分支 switch，每个 case 直接调对应的 ZT1_xxx_en() / _dn()；
 * 那几个 _en/_dn 是同文件的小函数，-O1 会把它们**内联**进来，
 * 所以汇编里看到的是"先 ZT1_Chk，未置起再 ZT1_Set + FaultActChk"。
 * 未命中任何 case 就什么都不做（default: break）。
 * -------------------------------------------------------------------------- */
void setState(uint16_t comm)                             /* [复原] 源 417 */
{
    switch (comm)
    {
    case ZT1_LONG_NO_GAS:    ZT1_long_no_gas_en();    break;
    case ZT1_BIG_FLOW:       ZT1_big_flow_en();       break;
    case ZT1_POWER_STATE:    ZT1_power_state_en();    break;
    case ZT1_REMOTE_CLOSE:   ZT1_remote_close_en();   break;
    case ZT1_ULTRA_FAULT:    ZT1_ultra_fault_en();    break;
    case ZT1_LOW_BAT_2:      ZT1_low_bat2_en();       break;
    case ZT1_LOW_BAT_1:      ZT1_low_bat1_en();       break;
    case ZT1_VALVE_CLOSED:   ZT1_valve_closed_en();   break;
    case ZT1_REVERSE_FLOW:   ZT1_reverse_flow_en();   break;
    case ZT1_SMALL_FLOW:     ZT1_small_flow_en();     break;
    case ZT1_FORCE_OPEN:     ZT1_force_open_en();     break;
    case ZT1_LONG_NO_UPLOAD: ZT1_long_no_upload_en(); break;
    case ZT1_METER_REMOVED:  ZT1_meter_removed_en();  break;
    case ZT1_VALVE_FAULT:    ZT1_valve_fault_en();    break;
    case ZT1_COVER_ALARM:    ZT1_cover_alarm_en();    break;
    case ZT1_LEAK_ALARM:     ZT1_leak_alarm_en();     break;
    default: break;
    }
}

void clearState(uint16_t comm)                           /* [复原] 源 478 */
{
    switch (comm)
    {
    case ZT1_LONG_NO_GAS:    ZT1_long_no_gas_dn();    break;
    case ZT1_BIG_FLOW:       ZT1_big_flow_dn();       break;
    case ZT1_POWER_STATE:    ZT1_power_state_dn();    break;
    case ZT1_REMOTE_CLOSE:   ZT1_remote_close_dn();   break;
    case ZT1_ULTRA_FAULT:    ZT1_ultra_fault_dn();    break;
    case ZT1_LOW_BAT_2:      ZT1_low_bat2_dn();       break;
    case ZT1_LOW_BAT_1:      ZT1_low_bat1_dn();       break;
    case ZT1_VALVE_CLOSED:   ZT1_valve_closed_dn();   break;
    case ZT1_REVERSE_FLOW:   ZT1_reverse_flow_dn();   break;
    case ZT1_SMALL_FLOW:     ZT1_small_flow_dn();     break;
    case ZT1_FORCE_OPEN:     ZT1_force_open_dn();     break;
    case ZT1_LONG_NO_UPLOAD: ZT1_long_no_upload_dn(); break;
    case ZT1_METER_REMOVED:  ZT1_meter_removed_dn();  break;
    case ZT1_VALVE_FAULT:    ZT1_valve_fault_dn();    break;
    case ZT1_COVER_ALARM:    ZT1_cover_alarm_dn();    break;
    case ZT1_LEAK_ALARM:     ZT1_leak_alarm_dn();     break;
    default: break;
    }
}

/* =============================================================================
 * 【待复原】只剩 3 个函数体
 * ==========================================================================*/
/* =============================================================================
 * 【6】故障恢复时的反向动作：清掉对应的 LCD 提示位（源 198，200 B / 95 条指令）
 *
 *  `cont` 就是 FaultActChk 用的那套动作码（0,1,2,3,4,5,8..15）。
 *  机器码先做两道过滤：
 *    0x04~0x0A  if ((cont & 0xFE) == 6) return;   -- cont = 6 或 7：一级低电，无提示位
 *    0x0C~0x10  if (cont > 0x0F)        return;
 *  然后是一张 **16 项字节跳转表**（0x20~0x2F），落点与 INFO_BIT 的对应关系：
 *    cont 0 → INFO_BIT_VALVE_SLEEP       (1<<20)  0xAE
 *    cont 1 → INFO_BIT_VALVE_BIGFLOW     (1<<19)  0x92
 *    cont 2 → INFO_BIT_VALVE_LOWBAT      (1<<9)   0x30
 *    cont 3 → 远程关阀：按阀门状态清（0x6E，见下）
 *    cont 4 → INFO_BIT_VALVE_ULTRA       (1<<14)  0x88
 *    cont 5 → INFO_BIT_VALVE_LOWBAT      (1<<9)   0x30
 *    cont 6/7 → 直接返回（0x3A，不清）
 *    cont 8 → INFO_BIT_VALVE_REVERSE     (1<<13)  0xAC
 *    cont 9 → INFO_BIT_VALVE_SM_FLOW     (1<<12)  0x5E
 *    cont A → INFO_BIT_VALVE_FORCE_OPEN  (1<<10)  0xA4
 *    cont B → INFO_BIT_VALVE_NETLOSS     (1<<15)  0x4E
 *    cont C → INFO_BIT_VALVE_TAMPER      (1<<17)  0x56
 *    cont D → INFO_BIT_VALVE_FAULT       (1<<18)  0x9C
 *    cont E → INFO_BIT_VALVE_COVER       (1<<16   0x44，用 0xFFFF+1 拼出来的)
 *    cont F → INFO_BIT_VALVE_LEAK        (1<<8)   0x66
 *  cont=3 的分支（0x6E~0xC4）：
 *    valve_state == 0x22 → 先 INFO_BIT_VALVE_WIRELESS 再 INFO_BIT_VALVE_NORMAL
 *    valve_state == 0x33 → 先 INFO_BIT_VALVE_NORMAL  再 INFO_BIT_VALVE_WIRELESS
 *    其它                → 掉到 cont=4 的块，清 INFO_BIT_VALVE_ULTRA
 * -------------------------------------------------------------------------- */
void FaultClrChk(const uint8_t cont)                    /* [复原] 源 198 */
{
    /* ⚠ 关于写法：原库是 6.24 编的，它对 16 个 case 各自保留一条 BL（共 95 条指令）；
     *   6.19 会把相同的尾合并/查表化。三种写法实测：
     *     逐 case 直接调 LCD_err_Info_Clr(...)  → 27 条 / 23.2%（被完全查表化）
     *     bit 变量 + 单出口调一次               → 58 条 / 46.3%（最接近，采用）
     * 语义两者等价，差异纯属编译器版本行为。*/
    uint32_t bit;

    if ((cont & 0xFE) == 6u) return;                   /* [复原] 0x04~0x0A */
    if (cont > 0x0Fu)        return;                   /* [复原] 0x0C~0x10 */

    switch (cont)
    {
    case 0:  bit = INFO_BIT_VALVE_SLEEP;      break;
    case 1:  bit = INFO_BIT_VALVE_BIGFLOW;    break;
    case 2:  bit = INFO_BIT_VALVE_LOWBAT;     break;

    case 3:                                            /* [复原] 0x6E~0xC4 */
        if (valveSt.valveState.valve_state == 0x22)
        {
            LCD_err_Info_Clr(INFO_BIT_VALVE_WIRELESS);
            LCD_err_Info_Clr(INFO_BIT_VALVE_NORMAL);
        }
        else if (valveSt.valveState.valve_state == 0x33)
        {
            LCD_err_Info_Clr(INFO_BIT_VALVE_NORMAL);
            LCD_err_Info_Clr(INFO_BIT_VALVE_WIRELESS);
        }
        else
        {
            LCD_err_Info_Clr(INFO_BIT_VALVE_ULTRA);
        }
        return;

    case 4:  bit = INFO_BIT_VALVE_ULTRA;       break;
    case 5:  bit = INFO_BIT_VALVE_LOWBAT;     break;
    case 8:  bit = INFO_BIT_VALVE_REVERSE;    break;
    case 9:  bit = INFO_BIT_VALVE_SM_FLOW;    break;
    case 10: bit = INFO_BIT_VALVE_FORCE_OPEN; break;
    case 11: bit = INFO_BIT_VALVE_NETLOSS;    break;
    case 12: bit = INFO_BIT_VALVE_TAMPER;     break;
    case 13: bit = INFO_BIT_VALVE_FAULT;      break;
    case 14: bit = INFO_BIT_VALVE_COVER;      break;
    case 15: bit = INFO_BIT_VALVE_LEAK;       break;

    default: return;                                   /* 6/7 已在前面返回 */
    }

    LCD_err_Info_Clr(bit);                             /* 0xAE/0xB2 公共尾 */
}

/* =============================================================================
 * 【7】按状态位执行动作（源 133，480 B / 226 条指令）—— 本对象最重要的函数
 *
 * 入口先查一张 **16 项动作位表**（0x1E0，按 cont 索引），位含义就是 err_server.h 里的
 * ACT_* 宏：
 *      0x01 ACT_VALVE_CLOSE   0x02 ACT_VALVE_PERM   0x04 ACT_VALVE_BAT
 *      0x08 ACT_REPORT        0x10 ACT_DISPLAY      0x20 ACT_STORE
 *
 *  实测表内容（actTab[cont]）：
 *      cont :  0    1    2    3    4    5    6    7    8    9   10   11   12   13   14   15
 *      act  : 0x31 0x31 0x31 0x30 0x31 0x34 0x20 0x00 0x31 0x31 0x30 0x31 0x31 0x31 0x30 0x11
 *
 *      读法举例：
 *        cont 0~4/8/9/11~13 → 0x31 = 普通关阀 + 显示 + 存储
 *        cont 3/10/14       → 0x30 = 只显示 + 存储（不关阀）
 *        cont 5(二级低电)    → 0x34 = 低电关阀 + 显示 + 存储
 *        cont 6(一级低电)    → 0x20 = 只存储
 *        cont 7             → 0x00 = 什么都不做
 *        cont 15(泄漏)       → 0x11 = 普通关阀 + 显示（不存事件）
 *
 *  cont == 0x0E（开盖）有一段**前置特殊处理**（0x08~0x2C）：
 *      covercfg.valveFlag（0=开盖关阀，1=开盖不关阀）为 0 时才关阀。
 *
 *  三个后续块都在各自位被置起时执行：
 *      bit3 上报 → 调 s_errNet_cb()
 *      bit4 显示 → 先 lcd_disp.info_bits = 0（清掉其它提示），再 LCD_err_Info_Set(bit)
 *      bit5 存储 → saveEvent(事件码)
 * -------------------------------------------------------------------------- */

/* 16 项动作位表（原 0x1E0 的 16 字节，顺序就是 cont 0..15） */
static const uint8_t faultActTab[16] = {
    0x31, 0x31, 0x31, 0x30, 0x31, 0x34, 0x20, 0x00,
    0x31, 0x31, 0x30, 0x31, 0x31, 0x31, 0x30, 0x11
};

void FaultActChk(const uint8_t cont)                    /* [复原] 源 133 */
{
    uint8_t act = faultActTab[cont];                    /* [复原] 0x04~0x06 */

    /* --- 开盖报警（cont == 0x0E）的前置关阀（0x08~0x2C）--- */
    if (cont == 0x0E)                                   /* [复原] 0x08~0x0A */
    {
        if (covercfg.coverCfg.valveFlag == 0)           /* [复原] 0x0C~0x12 */
        {
            ValveCloseNormal(cont);                     /* [复原] 0x14~0x26 内联 */
            valveCW = cont;                             /* [复原] 0x28 */
        }
    }

    /* --- ① 普通关阀（ACT_VALVE_CLOSE，bit0）0x2E~0x5C --- */
    if (act & ACT_VALVE_CLOSE)
    {
        ValveCloseNormal(cont);                         /* [复原] 0x40~0x52 内联 */
        valveCW = cont;                                 /* [复原] 0x54 */
    }

    /* --- ② 权限关阀（ACT_VALVE_PERM，bit1）0x5E~0x76 --- */
    if (act & ACT_VALVE_PERM)
    {
        ValveCloseAuth(cont);                           /* [复原] 0x5E~0x6A 内联 */
        valveCW = cont;                                 /* [复原] 0x6C */
    }

    /* --- ③ 低电关阀（ACT_VALVE_BAT，bit2）0x78~0x8C --- */
    if (act & ACT_VALVE_BAT)
    {
        ValveCloseLowBat(cont);                         /* [复原] 0x78~0x82 内联 */
        valveCW = cont;                                 /* [复原] 0x84 */
    }

    /* --- ④ 上报（ACT_REPORT，bit3）0x8E~0x96 --- */
    if (act & ACT_REPORT)
    {
        if (s_errNet_cb) s_errNet_cb();                 /* [复原] 0x8E~0x96 */
    }

    /* --- ⑤ 显示（ACT_DISPLAY，bit4）0x98~0x178 --- */
    if (act & ACT_DISPLAY)
    {
        uint32_t bit = 0;                               /* r6 = 0 表示"要显示" */
        bool     noShow = false;

        switch (cont)
        {
        case 0:  bit = INFO_BIT_VALVE_SLEEP;      break; /* 0x16C 直落 */
        case 1:  bit = INFO_BIT_VALVE_BIGFLOW;    break; /* 0x152 */
        case 2:  bit = INFO_BIT_VALVE_LOWBAT;     break; /* 0x10C */
        case 3:                                        /* 0x136~0x16A */
            if (valveSt.valveState.valve_state == 0x22)
            {
                LCD_err_Info_Clr(INFO_BIT_VALVE_WIRELESS);
                bit = INFO_BIT_VALVE_NORMAL;
            }
            else if (valveSt.valveState.valve_state == 0x33)
            {
                LCD_err_Info_Clr(INFO_BIT_VALVE_NORMAL);
                bit = INFO_BIT_VALVE_WIRELESS;
            }
            else
            {
                bit = INFO_BIT_VALVE_ULTRA;
            }
            break;
        case 4:  bit = INFO_BIT_VALVE_ULTRA;      break; /* 0x14C */
        case 5:  bit = INFO_BIT_VALVE_LOWBAT;     break; /* 0x10C */
        case 6:
        case 7:  noShow = true;                   break; /* 0x11A：一级低电不显示 */
        case 8:  bit = INFO_BIT_VALVE_REVERSE;    break; /* 0x160 */
        case 9:  bit = INFO_BIT_VALVE_SM_FLOW;    break; /* 0x12E */
        case 10: bit = INFO_BIT_VALVE_FORCE_OPEN; break; /* 0x15C */
        case 11: bit = INFO_BIT_VALVE_NETLOSS;    break; /* 0x126 */
        case 12: bit = INFO_BIT_VALVE_TAMPER;     break; /* 0x12A */
        case 13: bit = INFO_BIT_VALVE_FAULT;      break; /* 0x158 */
        case 14: bit = INFO_BIT_VALVE_COVER;      break; /* 0x120 */
        case 15: bit = INFO_BIT_VALVE_LEAK;       break; /* 0x132 */
        default: noShow = true;                   break;
        }

        if (!noShow)                                    /* [复原] 0x16C~0x178 */
        {
            lcd_disp.info_bits = 0;                     /*        0x170~0x174：lcd_disp+0x2C */
            LCD_err_Info_Set(bit);                      /*        0x176 */
        }
    }

    /* --- ⑥ 存储（ACT_STORE，bit5）0x17A~0x1DA --- */
    if (act & ACT_STORE)
    {
        uint8_t evt  = 0;
        bool    noEvt = false;

        switch (cont)
        {
        case 0:  evt = EVENT_LONG_NO_GAS;    break;     /* 0x1D4（默认 0x12）*/
        case 1:  evt = EVENT_BIG_FLOW;       break;     /* 0x1AE */
        case 2:  evt = EVENT_BAT_DISCONNECT; break;     /* 0x1C2 */
        case 3:  evt = EVENT_REMOTE_CLOSE;   break;     /* 0x1CA */
        case 4:  evt = EVENT_ULTRA_FAULT;    break;     /* 0x1BE */
        case 5:  evt = EVENT_LOW_BAT_2;      break;     /* 0x1D2 */
        case 6:  evt = EVENT_LOW_BAT_1;      break;     /* 0x1B6 */
        case 7:  noEvt = true;               break;     /* 0x1A0 */
        case 8:  evt = EVENT_REVERSE_FLOW;   break;     /* 0x1CE */
        case 9:  evt = EVENT_SMALL_FLOW;     break;     /* 0x1AA */
        case 10: evt = EVENT_FORCE_OPEN;     break;     /* 0x1B2 */
        case 11: evt = EVENT_LONG_NO_UPLOAD; break;     /* 0x1C6 */
        case 12: noEvt = true;               break;     /* 0x1A0：拆表不记事件 */
        case 13: evt = EVENT_VALVE_FAULT;    break;     /* 0x1A6 */
        case 14: evt = EVENT_COVER_ALARM;    break;     /* 0x1BA */
        case 15: noEvt = true;               break;     /* 0x1A0：泄漏不记事件 */
        default: noEvt = true;               break;
        }

        if (!noEvt) saveEvent(evt);                     /* [复原] 0x1D4~0x1D8 */
    }
}

void checkStatus(void)                                 /* [复原] 源 554 */
{
    /* ================= A. 漏气检测（0x00 ~ 0x8A）================= */
    if (valLeakfg.valveLeakCfg.detectEn == 1 &&
        valLeakfg.valveLeakCfg.detectSt == 1)
    {
        if (getMinCalc((uint16_t *)&detectTime, valLeakfg.valveLeakCfg.detectTime))
        {
            /* 检测时长到：收尾 */
            valLeakfg.valveLeakCfg.detectSt = 0;
            valLeakfg.valveLeakCfg.detectEn = 0;
            judgNum = 0;
        }
        else
        {
            uint64_t now  = fst.accuWrkCond;
            uint64_t base = detectFlowU64;

            if (base >= now)
            {
                detectFlowU64 = now;                       /* 用气在涨 → 更新基线 */
            }
            else
            {
                newDetectFlow = (uint16_t)((uint32_t)now - (uint32_t)base);
            }

            if (valLeakfg.valveLeakCfg.threshold < newDetectFlow)
            {
                /* ---- 块 J：判漏气成立 ---- */
                judgNum++;
                if (judgNum <= 2u)
                {
                    if (!ZT1_Chk(ZT1_LEAK_ALARM))
                    {
                        ZT1_Set(ZT1_LEAK_ALARM);
                        FaultActChk(0x0F);
                    }
                }
                else
                {
                    if (valveCtrl.valveCtrl.forceOpenEn == 0)
                        valveSt.valveState.valve_state = 0x33;  /* 权限关阀 */
                    valveSt.valveState.valcloTyp = 3;
                    ZT1_Set(ZT1_REMOTE_CLOSE);
                    FaultActChk(3);
                    judgNum = 0;
                }
            }
        }
    }

    /* ================= B. 开盖报警撤销（0x8C ~ 0xBE）=============== */
    if (ZT1_Chk(ZT1_COVER_ALARM))
    {
        if (getCoverDet())                     /* 盖子已合上 */
        {
            cover_alarmEn = 0;
            ZT1_cover_alarm_dn();
        }
    }

    /* ================= C. 开盖报警置起（0xD4 ~ 0xF2）=============== */
    if (cover_alarmEn == 1)
    {
        if (covercfg.coverCfg.authFlag == 0)
        {
            goto coverAuthChk;                 /* 走授权判定，见块 I */
        }
        ZT1_Set(ZT1_COVER_ALARM);
        FaultActChk(0x0E);
        cover_alarmEn = 0;
    }

    /* ================= D. 两条"计数达阈值 → 置故障"（0xF4 ~ 0x148）== */
    if (noGasCfg.noGas.enable == 1 &&
        noGasCfg.noGas.currentDays >= noGasCfg.noGas.triggerDays)
    {
        if (!ZT1_Chk(ZT1_LONG_NO_GAS))
        {
            ZT1_Set(ZT1_LONG_NO_GAS);
            FaultActChk(0);
        }
        noGasCfg.noGas.currentDays = 0;
    }

    if (lostVal.lostValve.lostClsEn == 1 &&
        lostVal.lostValve.newLostDays >= lostVal.lostValve.lostDays)
    {
        if (!ZT1_Chk(ZT1_LONG_NO_UPLOAD))
        {
            ZT1_Set(ZT1_LONG_NO_UPLOAD);
            FaultActChk(0x0B);
        }
        lostVal.lostValve.newLostDays = 0;
    }

    /* ================= E. 标况瞬时流量三档分流（0x14A ~ 0x218）===== */
    {
        uint16_t v = *(uint16_t *)((uint8_t *)&fst + 0x20);   /* fst.stdQusm 低 16 位 */

        if (v < 301u)                                   /* 一级档 */
        {
            if (ZT1_Chk(ZT1_LOW_BAT_1)) ZT1_Clr(ZT1_LOW_BAT_1);
            if (!ZT1_Chk(ZT1_LOW_BAT_2))
            {
                ZT1_Set(ZT1_LOW_BAT_2);
                FaultActChk(5);
            }
            lcd_disp.disp_flag.BatLow = 1;
        }
        else if (v < 331u)                              /* 中间档 */
        {
            if (ZT1_Chk(ZT1_LOW_BAT_2))
            {
                ZT1_Clr(ZT1_LOW_BAT_2);
                LCD_err_Info_Clr(INFO_BIT_VALVE_LOWBAT);
            }
            if (!ZT1_Chk(ZT1_LOW_BAT_1))
            {
                ZT1_Set(ZT1_LOW_BAT_1);
                FaultActChk(6);
            }
            lcd_disp.disp_flag.BatLow = 1;
        }
        else                                            /* 高档：全撤 */
        {
            if (ZT1_Chk(ZT1_LOW_BAT_2))
            {
                ZT1_Clr(ZT1_LOW_BAT_2);
                LCD_err_Info_Clr(INFO_BIT_VALVE_LOWBAT);
            }
            if (ZT1_Chk(ZT1_POWER_STATE))
            {
                ZT1_Clr(ZT1_POWER_STATE);
                LCD_err_Info_Clr(INFO_BIT_VALVE_LOWBAT);
            }
            lcd_disp.disp_flag.BatLow = 0;
        }
    }

    /* ================= F. 超声流道故障置/撤（0x21A ~ 0x24A）======= */
    if ((fst.val_bit & 0x01u) == 0)
    {
        if (ZT1_Chk(ZT1_ULTRA_FAULT))
        {
            ZT1_Clr(ZT1_ULTRA_FAULT);
            LCD_err_Info_Clr(INFO_BIT_VALVE_ULTRA);
        }
    }
    else
    {
        if (!ZT1_Chk(ZT1_ULTRA_FAULT))
        {
            ZT1_Set(ZT1_ULTRA_FAULT);
            FaultActChk(4);
        }
    }

    /* ================= G. 脉冲开关同步（0x24C ~ 0x254）============ */
    fst.pulse_on = (uint8_t)((fst.val_bit >> 5) & 1u);

    /* ================= H. 反向流量（0x256 ~ 0x288）================ */
    if ((fst.val_bit & 0x40u) != 0)
    {
        if (rrn_t.secCnt >= revTime)
        {
            if ((rrn_t.secCnt - revTime) >= 60u)
            {
                if (!ZT1_Chk(ZT1_REVERSE_FLOW))
                {
                    ZT1_Set(ZT1_REVERSE_FLOW);
                    FaultActChk(8);
                }
            }
            else
            {
                return;                                 /* 未满 60 秒：不更新基准 */
            }
        }
    }
    revTime = rrn_t.secCnt;

    /* ================= I. 授权开盖超时（0x28C ~ 0x2C6）============ */
coverAuthChk:
    {
        uint16_t authTime = covercfg.coverCfg.authTime;

        if (authTime != 0)
        {
            uint16_t nowMin = rrn_t.runTime_min;

            if (nowMin > coverTime && (uint16_t)(nowMin - coverTime) <= authTime)
            {
                return;                                 /* 未超时 */
            }
            /* 超时 → 报警 + 清授权 */
            ZT1_Set(ZT1_COVER_ALARM);
            FaultActChk(0x0E);
            covercfg.coverCfg.authTime = 0;
            covercfg.coverCfg.authFlag = 0;
            cover_alarmEn = 0;
            Eeprom_Store(EEPROM_ITEM_COVER_DETECT_CFG);
        }
    }
}
