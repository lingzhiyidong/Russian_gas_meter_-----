#ifndef __ERR_SERVER_H__
#define __ERR_SERVER_H__
#include "stdbool.h"
#include "ddl.h"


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
#define ACT_VALVE_CLOSE    0x01   /* 普通关阀 */
#define ACT_VALVE_PERM     0x02   /* 权限关阀 */
#define ACT_VALVE_BAT      0x04   /* 低电关阀 */
#define ACT_REPORT         0x08   /* 上报 */
#define ACT_DISPLAY        0x10   /* 显示 */
#define ACT_STORE          0x20   /* 存储 */
#define ACT_KEY_O          0x40   /* 按键开阀 */


typedef void (*drv_errNetUp_t)(void);
void drv_errNetUp_register_cb(drv_errNetUp_t cb);
void setState(uint16_t comm);
void clearState(uint16_t comm);
void setDetectTime(uint16_t time);
void checkStatus(void);
void FaultActChk(const uint8_t cont);
bool ZT1_low_bat2_chk(void);
#endif