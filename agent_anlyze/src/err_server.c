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

#include "stdbool.h"
#include "ddl.h"
#include "err_server.h"
#include "umu_data.h"        /* fst, ZT1_xxx 掩码, ZT1_Set/Clr/Chk */
#include "lcd_server.h"      /* lcd_disp, INFO_BIT_xxx, LCD_err_Info_Clr */
#include "params_data.h"     /* valveSt, valveCtrl */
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

/* ★ 校验用开关 `-DRECON_VERIFY`：
 *   s_errNet_cb / valveCW 的**真正读写点**在还没复原的 FaultActChk()/checkStatus() 里，
 *   单独编译本文件时它们是"只写不读"的 static，-O1 会把读写当死代码消掉，
 *   导致 drv_errNetUp_register_cb / getValveCw 的代码条数对不上（实测只剩 1~2 条）。
 *   加 volatile 保留访存即可逐条对齐；等 FaultActChk 复原后这个开关就没用了。*/
#ifdef RECON_VERIFY
#define RECON_STATIC static volatile
#else
#define RECON_STATIC static
#endif

/* [复原] 源行 ~9：上传回调指针（drv_errNetUp_register_cb 写入） */
RECON_STATIC drv_errNetUp_t s_errNet_cb;

/* [复原] 当前关阀方式；getValveCw() 返回它 */
RECON_STATIC uint8_t valveCW;

/* [复原] 覆盖报警使能（GLOBAL，源行 ~201） */
bool cover_alarmEn;
/* [复原] 开盖持续时间计数（GLOBAL，源行 ~200，2 字节） */
uint16_t coverTime;

/* [复原] 阀门动作检测用静态量 */
static uint16_t detectTime;
static uint16_t newDetectFlow;
static uint8_t  detectFlow[8];
static uint8_t  judgNum;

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
#if 0
/* 源 133，480 B / 226 条指令 —— 按状态位走"关阀/上报/显示/存储"动作 */
void FaultActChk(const uint8_t cont) { /* TODO */ }

/* 源 198，200 B / 95 条指令 —— 故障恢复时的反向动作 */
void FaultClrChk(const uint8_t cont) { /* TODO */ }

/* 源 541，80 B / 45 条指令 —— 记录阀门动作检测起始时间 */
void setDetectTime(uint16_t time) { /* TODO */ }

/* 源 417，608 B / 233 条指令 */
void setState(uint16_t comm) { /* TODO */ }

/* 源 478，592 B / 237 条指令 */
void clearState(uint16_t comm) { /* TODO */ }

/* 源 554，800 B / 368 条指令 —— 周期性状态复核 */
void checkStatus(void) { /* TODO */ }
#endif
