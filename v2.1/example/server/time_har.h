#ifndef __TIME_HAR_H__
#define __TIME_HAR_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：time_har.h
 * 作用：时间基准与延时工具 —— 硬件 RTC（走时）+ LPTIM0（50ms 定时中断）+
 *       各种"超时/周期"判断 + BCD/Unix 时间戳转换。
 * 硬件：RTC 由外部 32.768kHz 晶振驱动；LPTIM0 时钟源也取 XTL（外部晶振），
 *       ARR = 63898 → 50ms 一次中断，秒计数由中断累加。
 * =========================================================================*/

/* 运行时钟 / 计数器集合（全局实例 rrn_t，.bss 段）
 * 主循环里所有"多少秒/多少分钟到了没"的判断都靠它 */
typedef struct {
	uint32_t secCnt;            //秒计数（上电后累计秒数，也用作通用秒级时间戳）
    uint8_t iR_time;            //红外标定时间计时（红外口无活动多久，>=4 秒重开接收）
    uint8_t pulseSw_time;       //脉冲开关计时（配合 fst.pulseSw 做标定脉冲输出）
	uint8_t getMin;             //分钟计时，60秒为1分钟
	uint8_t getHour;            //时计时，60分钟1小时
	
	uint8_t upDataTime_hour;    //运行时间-小时（累计运行小时数）
	uint8_t key_time;           //按键计数（按键按住多少秒，getKeyFlag 用它判长短按）
	uint16_t runTime_min;       //运行时间：分钟-0点开始计时 -分钟计时（当天第几分钟）
	uint16_t no_flow_hour;      //无用气天数计算用（连续多少小时无流量）
	uint16_t no_upload_hour;    //长期失联（连续多少小时没成功上传）
	
	bool temp;                  //临时标志位（内部暂存用）
}RunRtcNum_t;
/* 上面这个结构的全局实例（在 time_har.c 里定义） */
extern RunRtcNum_t rrn_t;

//rrn_t.runTime_min
/* RTC 初始化并启动走时（上电时由 sysinit 调用） */
void drv_RtcCfg(void);
/* 读取当前时间
 * time : 输出 6 字节 BCD 时标，顺序为 时:分:秒:日:月:年（具体以驱动约定为准） */
void getTime(uint8_t *time);
/* LPTIM0 初始化：外部晶振做时钟源、50ms 中断一次、用于秒计数与各种计时 */
void drv_LPTimer0Init(void);
/* 秒级超时判断：从上次查询起经过了 timeout 秒就返回 true 并把基准时间刷新
 * sec     : 时间基准变量地址（首次调用自动初始化）
 * timeout : 超时秒数
 * 返回 true=到时（并重置基准），false=还没到 */
bool getSecCalc(uint32_t *sec,const uint16_t timeout);
/* 分钟级超时判断：用法同 getSecCalc，单位分钟
 * min     : 时间基准变量地址
 * timeout : 超时分钟数 */
bool getMinCalc(uint16_t *min,const uint8_t timeout);
/* 50 毫秒级超时判断：用法同 getSecCalc，单位 50ms
 * ms      : 时间基准变量地址
 * timeout : 超时的 50ms 个数 */
bool get50MsCalc(uint32_t *ms,const uint16_t timeout);
/* 取全局秒计数（上电以来的秒数，等价于 rrn_t.secCnt） */
uint32_t getG_Secconds(void);
/* 设置 RTC 时间
 * time : 6 字节 BCD 时标（时:分:秒:日:月:年）
 * 返回 0=成功，非 0=失败 */
uint8_t setRtcTime(uint8_t *time);
/* 6 字节 BCD 时标（时:分:秒:日:月:年）→ Unix 时间戳（秒） */
uint32_t GetUnixTimestamp(uint8_t time[6]);
/* BCD 码转十六进制数值（例如 0x25 → 25） */
uint8_t BcdToHex_Byte(uint8_t bcd_byte) ;
/* 十六进制数值转 BCD 码（例如 25 → 0x25） */
uint8_t HexToBcd_Byte(uint8_t hex);
/* Unix 时间戳 → 6 字节 BCD 时标（时:分:秒:日:月:年）
 * unix_ts : 秒级时间戳
 * time    : 输出缓冲区（6 字节）
 * 返回 0=成功 */
uint8_t UnixTimestampToBcdTime(uint32_t unix_ts, uint8_t time[6]);
/* Modbus 用的 Unix 时间戳（按 Modbus 约定换算，与 GetUnixTimestamp 用法场景不同） */
uint32_t Modbus_GetUnixTimestamp(void);
/* 取当前日期的"日"数值（1~31） */
uint8_t getTimeDay(void);
/* 取当前时间的 秒 和 分钟
 * sec : 输出 当前秒（0~59）
 * min : 输出 当前分钟（0~59） */
void getTimeSec(uint8_t *sec,uint16_t *min);
/* 日期确认回调类型（年月日均为 BCD/十六进制数值） */
typedef void (*setDate_t)(uint8_t year,uint8_t mon,uint8_t day);
/* 注册"日期确认"回调（callbackInit() 里注册一次，实际指向 cmd_SetDate） */
void register_setDate(setDate_t cb);
/* 跨天事件回调类型（无参） */
typedef void (*drv_rtc_day_t)(void);
/* 注册跨天回调（callbackInit() 里注册一次） */
void drv_rtc_day_register_cb(drv_rtc_day_t cb);
/* 读取当前日期
 * time : 输出日期（日/月/年，格式与 getTime 一致但只填日期部分） */
void getTimeDate(uint8_t *time);
#endif
