#ifndef __HC32L196_WZ_DATA_H__
#define __HC32L196_WZ_DATA_H__
#include <stdint.h>
#include "stdbool.h"
/*==========================================================*/
//流量数据 // 基表数据帧结构体 

typedef struct __attribute__ ((packed))
{
    uint64_t accuWrkCond;   // 8字节  工况累积量 0.01L
    uint32_t  wrkQusm;      // 1字节  工况瞬时流量 0.01L/h
    uint64_t accuStdCond;   // 8字节  标况累积量 0.01L
    uint32_t  stdQusm;      // 3字节  标况瞬时流量 0.01L/h
    uint16_t soundSpeed;    // 2字节  声速 0.1m/s
    uint16_t temperature;   // 2字节  温度 0.01℃ (最高位符号位)
    uint16_t pressure;      // 2字节  压力 0.01kPa
    uint16_t ibat;          // 2字节  内电池电压 0.01V
    uint16_t ebat;          // 2字节  外电池电压 0.01V
		uint8_t neg_flow_cnt;		//负流量次数 ，超过4次判断为负流量
		uint8_t pos_flow_cnt;		//正流量次数，大于1次才开始计算
		uint32_t oldTime;				//毫秒时间计算
		bool data_rdy;					//数据就绪
		bool pulseSw;					  //脉冲开关
	
		uint8_t maxFlowCnt;			//大流量次数，1分钟关阀
		uint8_t minFlowCnt;			//小流量磁场，1分钟关阀
} FrameStruct_t;
extern FrameStruct_t fst;
/*-------------------------------------------------------------*/

/*==========================================================*/
// 基表型号枚举 (燃气表专用)
typedef enum {
    METER_UNDEFINED = 0x00,  // 未定义
    METER_G1_6      = 0x01,  // G1.6
    METER_G2_5      = 0x02,  // G2.5
    METER_G4        = 0x03,  // G4
    METER_G6        = 0x04,  // G6
    METER_G10       = 0x05,  // G10
    METER_G16       = 0x06,  // G16
    METER_G25       = 0x07,  // G25
    METER_G40       = 0x08   // G40
} MeterModel_e;
extern const char *const meterModelTable[];

#define DEVICE_ID_LEN 7U  //表号位数
typedef struct {
    // 基础配置参数（0-31字节）

    uint8_t  meter_method;         		 	// 计量方式---超声计量
    uint16_t start_threshold;           // 始动流量，单位：0.01L
    uint16_t eter_sta;									//表状态
		uint16_t eter_sta_act;							//表状态动作执行确认
		uint16_t Version;									 	//固件版本号:3.0.0,表示为：300
	
		uint8_t  meterType;    // 基表型号 	
    uint8_t  meter_type;              	 	// 计量类型---后付费	
    uint8_t  device_id[DEVICE_ID_LEN];   // 设备唯一ID	
		uint8_t  baseMeterCfg;  // 基表生成配置 0=工况模式/1=标况模式	
		uint8_t  enPComp;										//压力补偿开启//0开启，1关闭

} RunParam_t;

extern RunParam_t g_run_param;












































#endif