#include "time_har.h"
#include "rtc.h"
#include "lptim.h"
#include "time.h"

static setDate_t s_set_date_cb=NULL;
void register_setDate(setDate_t cb)
{
	s_set_date_cb = cb;
}
//日闹钟使能
static drv_rtc_day_t s_rtc_day_cb = NULL;
void drv_rtc_day_register_cb(drv_rtc_day_t cb)
{
	s_rtc_day_cb = cb;
}
void drv_RtcCfg(void)
{
    stc_rtc_initstruct_t RtcInitStruct;
    Sysctrl_SetPeripheralGate(SysctrlPeripheralRtc,TRUE);//RTC模块时钟打开
    RtcInitStruct.rtcAmpm = RtcPm;                       //24小时制
    RtcInitStruct.rtcClksrc = RtcClkXtl;                 //外部低速时钟
    RtcInitStruct.rtcPrdsel.rtcPrdsel = RtcPrds;            //周期中断类型PRDX
    RtcInitStruct.rtcPrdsel.rtcPrds = RtcNone;                //周期中断时间间隔 1秒
    RtcInitStruct.rtcTime.u8Second = 0x55;               //配置RTC时间
    RtcInitStruct.rtcTime.u8Minute = 0x01;
    RtcInitStruct.rtcTime.u8Hour   = 0x10;
    RtcInitStruct.rtcTime.u8Day    = 0x17;
    RtcInitStruct.rtcTime.u8DayOfWeek = 0x04;
    RtcInitStruct.rtcTime.u8Month  = 0x04;
    RtcInitStruct.rtcTime.u8Year   = 0x26;
    RtcInitStruct.rtcCompen = RtcCompenEnable;           // 使能时钟误差补偿
    RtcInitStruct.rtcCompValue =  0;                      //补偿值  根据实际情况进行补偿
    Rtc_Init(&RtcInitStruct);
		stc_rtc_alarmtime_t RtcAlmStruct;
		DDL_ZERO_STRUCT(RtcAlmStruct);
		RtcAlmStruct.RtcAlarmSec = 0x00;
    RtcAlmStruct.RtcAlarmMinute = 0x00;
    RtcAlmStruct.RtcAlarmHour = 0x00;
    RtcAlmStruct.RtcAlarmWeek = 0x7f;                    //从周一到周日，每天0000启动一次闹铃    
    Rtc_SetAlarmTime(&RtcAlmStruct);                     //配置闹铃时间   
		Rtc_ClearAlmfItStatus();       //清中断标志位		
    Rtc_AlmIeCmd(TRUE);                                  //使能闹钟中断
    EnableNvic(RTC_IRQn, IrqLevel3, TRUE);               //使能RTC中断向量
		
    Rtc_Cmd(TRUE);                                       //使能RTC开始计数
    Rtc_StartWait();                                      //启动RTC计数，如果要立即切换到低功耗，需要执行此函数    
}

void Rtc_IRQHandler(void)
{
    if (Rtc_GetAlmfItStatus() == TRUE) //闹铃中断
    {
        Rtc_ClearAlmfItStatus();       //清中断标志位
				if(s_rtc_day_cb!=NULL) s_rtc_day_cb();

    }
}

uint8_t setRtcTime(uint8_t *time)
{
	if(time == NULL) return 1;
		uint8_t n,i;
		uint8_t Result=0;
 
		Sysctrl_ClkSourceEnable(SysctrlClkXTL,TRUE);     //配置XTL作为RTC时钟
    stc_rtc_initstruct_t RtcInitStruct;
    Sysctrl_SetPeripheralGate(SysctrlPeripheralRtc,TRUE);   //RTC模块时钟打开
    RtcInitStruct.rtcAmpm = RtcPm;                          //24小时制
    RtcInitStruct.rtcClksrc = RtcClkXtl;                    //外部低速时钟
    RtcInitStruct.rtcPrdsel.rtcPrdsel = RtcPrds;            //周期中断类型PRDX
		RtcInitStruct.rtcPrdsel.rtcPrds = RtcNone;           //不产生周期中断
    RtcInitStruct.rtcTime.u8Second = time[5];
    RtcInitStruct.rtcTime.u8Minute = time[4];
    RtcInitStruct.rtcTime.u8Hour   = time[3];
    RtcInitStruct.rtcTime.u8Day    = time[2];
    RtcInitStruct.rtcTime.u8DayOfWeek = 0;
    RtcInitStruct.rtcTime.u8Month  = time[1];
    RtcInitStruct.rtcTime.u8Year   = time[0];
    RtcInitStruct.rtcCompen = RtcCompenEnable;
    RtcInitStruct.rtcCompValue = 0;                         //补偿值 根据实际情况进行补偿

		Rtc_Cmd(FALSE);
 
		stc_rtc_alarmtime_t RtcAlmStruct;
		DDL_ZERO_STRUCT(RtcAlmStruct);
		RtcAlmStruct.RtcAlarmSec = 0x00;
    RtcAlmStruct.RtcAlarmMinute = 0x00;
    RtcAlmStruct.RtcAlarmHour = 0x00;
    RtcAlmStruct.RtcAlarmWeek = 0x7f;                    //从周一到周日，每天0000启动一次闹铃    
    Rtc_SetAlarmTime(&RtcAlmStruct);                     //配置闹铃时间   
		Rtc_ClearAlmfItStatus();       //清中断标志位		
    Rtc_AlmIeCmd(TRUE);                                  //使能闹钟中断
    EnableNvic(RTC_IRQn, IrqLevel3, TRUE);               //使能RTC中断向量
																					//使能RTC开始计数
		
		stc_rtc_time_t tempTime;
		for(n=0;n<3;n++)
		{
			Rtc_Init(&RtcInitStruct);
			Rtc_Cmd(TRUE); 
			Rtc_ReadDateTime(&tempTime);
			Result =1;
			for(i=0;i<7;i++)
			{
				if(((uint8_t *)&tempTime)[i] != ((uint8_t *)&RtcInitStruct.rtcTime)[i])
				{
					break;
				}
			}
			if(i==7)
			{
				Result=0;
				break;
			}
		}
		Rtc_StartWait(); 
		if(Result==0)
		{
			if(s_set_date_cb!=NULL)
			{
				s_set_date_cb(BcdToHex_Byte(tempTime.u8Year),BcdToHex_Byte(tempTime.u8Month),BcdToHex_Byte(tempTime.u8Day));
			}
		}

	return Result;
}
//BCD格式转换================================================================================
uint8_t BcdToHex_Byte(uint8_t bcd_byte) {
	if(bcd_byte==0) return 0;
    uint8_t high = (bcd_byte >> 4) & 0xF; // 高4位（十位）
    uint8_t low  = bcd_byte & 0xF;        // 低4位（个位）
    
    if (high > 9 || low > 9) {
        return 0; 
    }
    
    return (high * 10) + low;
}

 uint8_t HexToBcd_Byte(uint8_t hex)
{
    return ((hex / 10) << 4) | (hex % 10);
}

//时间戳
#define TIME_ZONE_OFFSET_SEC (8 * 3600)
//系统时间戳
uint32_t Modbus_GetUnixTimestamp(void) {

    struct {
        uint16_t year;   // 年（如2026）
        uint8_t  month;  // 月（1-12）
        uint8_t  day;    // 日（1-31）
        uint8_t  hour;   // 时（0-23）
        uint8_t  min;    // 分（0-59）
        uint8_t  sec;    // 秒（0-59）
    } rtc_time;
		
		stc_rtc_time_t tempTime;
    Rtc_ReadDateTime(&tempTime);
    rtc_time.year  = 2000U+BcdToHex_Byte(tempTime.u8Year);
    rtc_time.month = BcdToHex_Byte(tempTime.u8Month);
    rtc_time.day   = BcdToHex_Byte(tempTime.u8Day);
    rtc_time.hour  = BcdToHex_Byte(tempTime.u8Hour);
    rtc_time.min   = BcdToHex_Byte(tempTime.u8Minute);
    rtc_time.sec   = BcdToHex_Byte(tempTime.u8Second);
 
    struct tm tm_time = {0};
    tm_time.tm_year = rtc_time.year - 1900;  // tm_year = 年份 - 1900
    tm_time.tm_mon  = rtc_time.month - 1;    // tm_mon = 月份 - 1（0-11）
    tm_time.tm_mday = rtc_time.day;          // 日（1-31）
    tm_time.tm_hour = rtc_time.hour;         // 时（0-23）
    tm_time.tm_min  = rtc_time.min;          // 分（0-59）
    tm_time.tm_sec  = rtc_time.sec;          // 秒（0-59）
		tm_time.tm_isdst  = -1;          // 秒（0-59）

    time_t unix_ts = mktime(&tm_time);
if (unix_ts != -1) {
        unix_ts -= TIME_ZONE_OFFSET_SEC;
    }
    return (uint32_t)unix_ts;  

}

//时间戳计算 
uint32_t GetUnixTimestamp(uint8_t time[6])
{
	struct tm tm_time = {0};
    tm_time.tm_year = (2000U+BcdToHex_Byte(time[0]))-1900;  // tm_year = 年份 - 1900
    tm_time.tm_mon  = BcdToHex_Byte(time[1]) - 1;    // tm_mon = 月份 - 1（0-11）
    tm_time.tm_mday = BcdToHex_Byte(time[2]);          // 日（1-31）
    tm_time.tm_hour = BcdToHex_Byte(time[3]);         // 时（0-23）
    tm_time.tm_min  = BcdToHex_Byte(time[4]);          // 分（0-59）
    tm_time.tm_sec  = BcdToHex_Byte(time[5]);          // 秒（0-59）
		tm_time.tm_isdst  = -1;          // 秒（0-59）	
	time_t unix_ts = mktime(&tm_time);
	if (unix_ts != -1) {
        unix_ts -= TIME_ZONE_OFFSET_SEC;
    }
    return (uint32_t)unix_ts; 	
}

//时间戳转换
uint8_t UnixTimestampToBcdTime(uint32_t unix_ts, uint8_t time[6])
{
    // 1. 先补偿时区偏移（和GetUnixTimestamp函数逻辑对称）
    time_t ts = (time_t)unix_ts + TIME_ZONE_OFFSET_SEC;
    
    // 2. 转换为本地时间结构体（分解年月日时分秒）
    struct tm tm_time = {0};
    struct tm *p_tm = localtime(&ts);
    if (p_tm == NULL) {
        return 0; // 时间戳无效，转换失败
    }
    tm_time = *p_tm; // 拷贝结构体，避免指针悬空

    // 3. 解析时间字段并转换为BCD码（匹配你的原函数格式）
    time[0] = HexToBcd_Byte(tm_time.tm_year - 100); // tm_year=126（2026）→ 26 → 0x26
    time[1] = HexToBcd_Byte(tm_time.tm_mon + 1);    // tm_mon=2（3月）→ 3 → 0x03
    time[2] = HexToBcd_Byte(tm_time.tm_mday);       // 日期直接转换
    time[3] = HexToBcd_Byte(tm_time.tm_hour);       // 小时直接转换
    time[4] = HexToBcd_Byte(tm_time.tm_min);        // 分钟直接转换
    time[5] = HexToBcd_Byte(tm_time.tm_sec);        // 秒数直接转换

    return 1; // 转换成功
}

//获取时间，
void getTime(uint8_t *time)
{
		stc_rtc_time_t tempTime;
    Rtc_ReadDateTime(&tempTime);
    time[0]  = tempTime.u8Year;
    time[1] = tempTime.u8Month;
    time[2]   = tempTime.u8Day;
    time[3]  = tempTime.u8Hour;
    time[4]   = tempTime.u8Minute;
    time[5]   = tempTime.u8Second;	
}
//获取年月日
void getTimeDate(uint8_t *time)
{
		stc_rtc_time_t tempTime;
    Rtc_ReadDateTime(&tempTime);
    time[0]  = BcdToHex_Byte(tempTime.u8Year);
    time[1] = BcdToHex_Byte(tempTime.u8Month);	
		time[2] = BcdToHex_Byte(tempTime.u8Day);	
}
//获取日
uint8_t getTimeDay(void)
{
		stc_rtc_time_t tempTime;
    Rtc_ReadDateTime(&tempTime);	
		return BcdToHex_Byte(tempTime.u8Day);	
}
//获取秒
void getTimeSec(uint8_t *sec,uint16_t *min)
{
		stc_rtc_time_t tempTime;
    Rtc_ReadDateTime(&tempTime);	
		*min = BcdToHex_Byte(tempTime.u8Hour)*60+BcdToHex_Byte(tempTime.u8Minute);
		*sec = BcdToHex_Byte(tempTime.u8Second);
		rrn_t.secCnt = *sec;
}
/*=======================================================================================*/
RunRtcNum_t rrn_t={0};
//定时器
void drv_LPTimer0Init(void)
{
    stc_lptim_cfg_t    stcLptCfg;    
    DDL_ZERO_STRUCT(stcLptCfg);

    ///< 使能LPTIM0 外设时钟
    Sysctrl_SetPeripheralGate(SysctrlPeripheralLpTim0, TRUE);
    stcLptCfg.enGate   = LptimGateLow;
    stcLptCfg.enGatep  = LptimGatePLow;
    stcLptCfg.enTcksel = LptimXtl;
    stcLptCfg.enCt     = LptimTimerFun;     //计数器功能
    stcLptCfg.enMd     = LptimMode2;        //工作模式为模式2：自动重装载16位计数器/定时器
    stcLptCfg.u16Arr   = 63898;             //预装载寄存器值 //32767 1秒 //63898 50毫秒
	  stcLptCfg.enPrs    = LptimPrsDiv1;
    Lptim_Init(M0P_LPTIMER0, &stcLptCfg);

    Lptim_ClrItStatus(M0P_LPTIMER0);        //清除中断标志位
    Lptim_ConfIt(M0P_LPTIMER0, TRUE);       //允许LPTIMER中断    
    EnableNvic(LPTIM_0_1_IRQn, IrqLevel0, TRUE); 
		Lptim_Cmd(M0P_LPTIMER0, true);
}
static volatile uint32_t g_seconds = 0;  // 秒计数器，中断里递增
static volatile uint8_t minJs =0;


void LpTim0_IRQHandler(void)
{
    if (TRUE == Lptim_GetItStatus(M0P_LPTIMER0))
    {
        Lptim_ClrItStatus(M0P_LPTIMER0);//清除LPTIMER0的中断标志位      
        if (g_seconds >= 4294965u) {
            g_seconds = 0;   // 归零，重新从 0 秒开始
        } else {
            g_seconds++;
        }
				//50毫秒中断
					minJs++;
					if(minJs>=20)
					{
						rrn_t.secCnt++; //秒计时
						rrn_t.getMin++;
						rrn_t.key_time++;
						minJs =0;
					}

				if(rrn_t.getMin>=60) //1分钟
				{
					rrn_t.runTime_min++;
					rrn_t.getHour++;
					rrn_t.getMin =0;
				}
				
				if(rrn_t.getHour>=60) //小时
				{
					rrn_t.upDataTime_hour++;
					rrn_t.no_flow_hour++;
					rrn_t.no_upload_hour++;
					rrn_t.getHour=0;
				}
				rrn_t.pulseSw_time++; //脉冲开关
				rrn_t.iR_time++; //红外开关
    }
}
// ==================== 50毫秒时间计算 ====================
bool get50MsCalc(uint32_t *ms,const uint16_t timeout)
{
	if (timeout == 0) return false;
	if(g_seconds>*ms)
	{
		uint32_t tempSec= g_seconds-*ms;
		if(tempSec>=timeout)
		{
			*ms = g_seconds;
			return true;			
		}
	}else if(g_seconds<*ms)
	{
		*ms = g_seconds;
	}
	return false;
}

uint32_t getG_Secconds(void)
{
	return g_seconds;
}

// ==================== 秒时间计算 ====================
bool getSecCalc(uint32_t *sec,const uint16_t timeout)
{
	if (timeout == 0) return false;
	if(*sec==0) *sec = rrn_t.secCnt;
	if(rrn_t.secCnt>*sec) 
	{
		uint32_t tempSec= rrn_t.secCnt-*sec;
		if(tempSec>=timeout)
		{
			*sec = rrn_t.secCnt;
			return true;
		}
	}else if(rrn_t.secCnt<*sec)
	{
		*sec = rrn_t.secCnt;
	}
	return false;
}
// ==================== 分钟时间计算 ====================
bool getMinCalc(uint16_t *min,const uint8_t timeout)
{
	if (timeout == 0) return false;
	if(rrn_t.runTime_min>*min)
	{
		uint16_t tempMin = rrn_t.runTime_min-*min;
		
		if(tempMin>=timeout)
		{
			*min = rrn_t.runTime_min;
			return true;
		}
	}else if(rrn_t.runTime_min<*min)
	{
		*min = rrn_t.runTime_min;
	}
	
	return false;
}
// ==================== 获取当前毫秒数 ====================
uint32_t Get_Total_System_Ms(void)
{
    uint32_t sec1, sec2;
    uint16_t cnt;

	//50毫秒计数，
    do {
        __disable_irq();
        sec1 = g_seconds;                    // 第一次读秒数
        cnt  = (uint16_t)(M0P_LPTIMER0->CNT); // 读计数器
        sec2 = g_seconds;                    // 第二次读秒数
        __enable_irq();
    } while (sec1 != sec2);                   // 如果期间秒数跳变了，重读

    return (sec1 * 50) + (((uint32_t)cnt * 1000UL) >> 15)	;		
}


