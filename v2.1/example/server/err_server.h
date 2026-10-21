#ifndef __ERR_SERVER_H__
#define __ERR_SERVER_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：err_server.h
 * 作用：故障/事件处理层 —— 事件码定义、状态位动作、故障判定与执行。
 * 核心数据：全局 fst.status（16 位状态字，在 umu_data.h 里定义 ZT1_xxx 掩码），
 *           以及 lcd_disp.info_bits（LCD 提示位）。
 * 大部分实现都在预编译库 err_server.o 里（setState/clearState/checkStatus 等）。
 * =========================================================================*/


/* 事件记录码：写进 EEPROM 事件日志 / 上报服务器时用的事件类型编号 */
typedef enum __attribute__ ((packed))
{
    EVENT_BAT_DISCONNECT    = 0x01,   /* 电池断电           */
    EVENT_BIG_FLOW          = 0x02,   /* 流量超上限（大流量）*/
    EVENT_REED_FAULT        = 0x04,   /* 干簧管故障         */
    EVENT_MAG_INTERFERE     = 0x05,   /* 磁干扰             */
    EVENT_LOW_BAT_1         = 0x06,   /* 一级低电           */
    EVENT_LOW_BAT_2         = 0x07,   /* 二级低电           */
    EVENT_ULTRA_FAULT       = 0x0B,   /* 超声波计量故障     */
    EVENT_REVERSE_FLOW      = 0x0C,   /* 反向流量           */
    EVENT_SMALL_FLOW        = 0x0D,   /* 小流量故障         */
    EVENT_REMOTE_CLOSE      = 0x0E,   /* 远程关阀           */
    EVENT_REMOTE_OPEN       = 0x0F,   /* 远程开阀           */
    EVENT_FORCE_OPEN        = 0x10,   /* 强制开阀           */
    EVENT_LONG_NO_GAS       = 0x12,   /* 长时间不用气       */
    EVENT_LONG_NO_UPLOAD    = 0x13,   /* 长时间不上传       */
    EVENT_COVER_ALARM       = 0x19,   /* 开盖报警           */
    EVENT_VALVE_FAULT       = 0x38    /* 阀门故障           */
} EventAlarm_e;

/* ============ 状态动作标志位 ============ */
/* 某个状态位被置起后"要执行什么动作"的位掩码，FaultActChk() 按它决定关阀/上报/显示/存储 */
#define ACT_VALVE_CLOSE    0x01   /* 普通关阀 */
#define ACT_VALVE_PERM     0x02   /* 权限关阀（不因开阀指令自动恢复） */
#define ACT_VALVE_BAT      0x04   /* 低电关阀 */
#define ACT_REPORT         0x08   /* 上报（联网上传） */
#define ACT_DISPLAY        0x10   /* 显示（LCD 提示） */
#define ACT_STORE          0x20   /* 存储（写 EEPROM 事件日志） */
#define ACT_KEY_O          0x40   /* 按键开阀 */


/* "需要上传"回调类型（无参，内部会去触发一次网络上报） */
typedef void (*drv_errNetUp_t)(void);
/* 注册上面的回调（callbackInit() 里注册一次） */
void drv_errNetUp_register_cb(drv_errNetUp_t cb);

/* 置位一个状态位（comm 为 ZT1_xxx 掩码，可多位或起来）
 * 内部逻辑：若该位当前还没置起 → 置位 + 调用 FaultActChk() 执行对应动作；
 *           若已置起则什么都不做（所以重复触发同一个故障不会重复记日志/关阀）。 */
void setState(uint16_t comm);

/* 清除一个状态位（comm 为 ZT1_xxx 掩码） */
void clearState(uint16_t comm);

/* 记录一次"阀门动作检测"的起始时间（分钟），用于判断开阀后多久没反应判阀门故障 */
void setDetectTime(uint16_t time);

/* 周期性状态复核：判拆表、判反向/小流量、判长期失联、判低电等
 * 由主循环 NormalMode() 每轮调用一次。 */
void checkStatus(void);

/* 按状态位执行对应动作（关阀/上报/显示/存储）
 * cont : 本次触发的是哪一位（ZT1_xxx 掩码），决定取哪组动作 */
void FaultActChk(const uint8_t cont);

/* 查询"二级低电"状态位
 * 返回 true=已二级低电，false=正常 */
bool ZT1_low_bat2_chk(void);
#endif
