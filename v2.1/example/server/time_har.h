#ifndef __TIME_HAR_H__
#define __TIME_HAR_H__
#include "stdbool.h"
#include "ddl.h"

typedef struct {
	uint32_t secCnt; //秒计数
    uint8_t iR_time;//红外标定时间计时
    uint8_t pulseSw_time;//脉冲开关
	uint8_t getMin;//分钟计时，60秒为1分钟
	uint8_t getHour;//时计时，60分钟1小时
	
	uint8_t upDataTime_hour;//运行时间-小时
	uint8_t key_time; //按键计数
	uint16_t runTime_min;//运行时间：分钟-0点开始计时 -分钟计时
	uint16_t no_flow_hour;//无用气天数计算用
	uint16_t no_upload_hour;//长期失联
	
	bool temp;
}RunRtcNum_t;
extern RunRtcNum_t rrn_t;

//rrn_t.runTime_min
void drv_RtcCfg(void);
void getTime(uint8_t *time);
void drv_LPTimer0Init(void);
bool getSecCalc(uint32_t *sec,const uint16_t timeout);
bool getMinCalc(uint16_t *min,const uint8_t timeout);
bool get50MsCalc(uint32_t *ms,const uint16_t timeout);
uint32_t getG_Secconds(void);
uint8_t setRtcTime(uint8_t *time);
uint32_t GetUnixTimestamp(uint8_t time[6]);
uint8_t BcdToHex_Byte(uint8_t bcd_byte) ;
uint8_t HexToBcd_Byte(uint8_t hex);
uint8_t UnixTimestampToBcdTime(uint32_t unix_ts, uint8_t time[6]);
uint32_t Modbus_GetUnixTimestamp(void);
uint8_t getTimeDay(void);
void getTimeSec(uint8_t *sec,uint16_t *min);
typedef void (*setDate_t)(uint8_t year,uint8_t mon,uint8_t day);
void register_setDate(setDate_t cb);
typedef void (*drv_rtc_day_t)(void);
void drv_rtc_day_register_cb(drv_rtc_day_t cb);
void getTimeDate(uint8_t *time);
#endif