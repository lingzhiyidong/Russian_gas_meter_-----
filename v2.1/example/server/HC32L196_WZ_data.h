#ifndef __HC32L196_WZ_DATA_H__
#define __HC32L196_WZ_DATA_H__
#include <stdint.h>
#include "stdbool.h"

/* ===========================================================================
 * 文件：HC32L196_WZ_data.h
 * 作用：早期"物联网直连版"的整机参数结构（表型号枚举 + 运行参数）。
 * !!! 警告：文件已废弃，且与 umu_data.h / params_data.h 都有**同名冲突** ——
 *     这里也定义了 FrameStruct_t / fst，和 umu_data.h 里的定义冲突，
 *     因此 HC32L196_WZ_data.c 已被 EIDE 工程放进 excludeList **不参与编译**。
 *     （FrameStruct_t/fst 与 umu_data.h 冲突；MeterModel_e/meterModelTable/DEVICE_ID_LEN
 *      与 params_data.h 冲突）。千万不要和这两个头一起 #include，否则会报重复定义。
 *     这里保留仅为历史参考。
 * =========================================================================*/

/*==========================================================*/
//流量数据 // 基表数据帧结构体 

/* 与 umu_data.h 里的 FrameStruct_t 同名冲突，见文件头警告（未参与编译） */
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
/* 同名冲突变量（未参与编译，见文件头） */
extern FrameStruct_t fst;
/*-------------------------------------------------------------*/

/*==========================================================*/
// 基表型号枚举 (燃气表专用)
/* 基表公称流量型号（G1.6 ~ G40），决定 u_devp[] 换算系数：
 * G1.6~G6 系数 10，G10~G40 系数 100（见 app/umu_ap.c 的 u_devp[]） */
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
/* 型号名称字符串表（下标与 MeterModel_e 对应，用于 LCD 显示型号/上报） */
extern const char *const meterModelTable[];

/* 表号（设备唯一 ID）的字节数，与 g_dev_info.serial_id[] 长度对应 */
#define DEVICE_ID_LEN 7U  //表号位数

/* 早期"运行参数"结构（现已被 params_data.h 里那套 EEPROM 参数结构取代，
 * 本结构未参与编译） */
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

/* 同名冲突变量（未参与编译，见文件头） */
extern RunParam_t g_run_param;


#endif
