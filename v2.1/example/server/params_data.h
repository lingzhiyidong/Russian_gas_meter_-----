#ifndef __PARAMS_DATA_H__
#define __PARAMS_DATA_H__
#include "stdbool.h"
#include "ddl.h"

//====================================================================
typedef enum {
    /* ---- 设备配置区 ---- */
    EEPROM_ITEM_VALVE_STATE=0,        /* 阀门状态 */
    EEPROM_ITEM_BASE_METER_CFG,     /* 基表配置 */
    EEPROM_ITEM_DEVICE_ID,          /* 表号(ID) */
    EEPROM_ITEM_TIME,               /* 时间(RTC) */
	
    /* ---- 流量/累积量区 ---- */
    EEPROM_ITEM_ACCUMULATE,         /* 累积量 */
    EEPROM_ITEM_ACCUMULATE_CLR,     /* 累积量清零 */
    EEPROM_ITEM_PRESS_COMPENSATE,   /* 压力补偿 */
    EEPROM_ITEM_FLOW_CORR,          /* 流量修正系数 */
    EEPROM_ITEM_YEAR_ACCUMULATE,    /* 近一年累积量 */

    /* ---- 网络/通讯区 ---- */
    EEPROM_ITEM_LOST_DAYS,          /* 失联天数 */
    EEPROM_ITEM_APN_CFG,            /* APN配置 */
    EEPROM_ITEM_UPLOAD_TIME_CFG,    /* 上传时间配置 */
    EEPROM_ITEM_KEY_CFG,            /* 密钥参数配置 */
		EEPROM_ITEM_IP,									/* IP地址*/
		EEPROM_ITEM_UPLOAD,							/* 上传冻结数据 */	
	
    /* ---- 阀门控制区 ---- */
    EEPROM_ITEM_LOW_FLOW_CLOSE,     /* 小流量关阀 */
    EEPROM_ITEM_HIGH_FLOW_CLOSE,    /* 大流量关阀 */
    EEPROM_ITEM_NOGAS_CLOSE,        /* 长时间不用气关阀 */
    EEPROM_ITEM_VALVE_CTRL,         /* 阀门控制数据 */

    /* ---- 冻结/历史区 ---- */
    EEPROM_ITEM_FREEZE_CFG,         /* 冻结参数配置 */
    EEPROM_ITEM_FREEZE_DATA,        /* 冻结数据存储 */
    EEPROM_ITEM_HISTORY_HOUR,       /* 历史数据存储-小时 */
    EEPROM_ITEM_HISTORY_DAY,        /* 历史数据存储-天 */

    /* ---- 安全检测区 ---- */
    EEPROM_ITEM_LEAK_DETECT_CFG,    /* 开阀漏气检测配置 */
    EEPROM_ITEM_COVER_DETECT_CFG,   /* 开盖检测配置 */

    /* ---- 事件区 ---- */
    EEPROM_ITEM_EVENT,              /* 事件存储 */

    EEPROM_ITEM_MAX                 /* 总数(哨兵，不可用作索引) */
} EepromItem_t;


//====================================================================
#define DEVICE_ID_LEN 7U  //表号位数
typedef struct __attribute__ ((packed)){
    uint8_t  	model;      // 表端型号，
		uint8_t		baseMeterCfg;//生产配置
		uint8_t 	enPComp; //压力补偿 0=无，1=补偿
    uint16_t  sw_ver;     // 软件版本，如 "V1.2.3"
		uint16_t 	CRC16;
    uint8_t  	serial_id[DEVICE_ID_LEN];    // 序列号/表号
    char 			prod_date[13];     // 编辑日期，格式：YYYYMMDD 或 距某基准日的天数
} mod_dev_p;

extern mod_dev_p g_dev_info; 
//g_dev_info.CRC16
//====================================================================
// 密钥配置（加密参数，紧凑对齐，可存共享内存/Flash）
#define KEYCFG_CFG_LEN  sizeof(KeyCfg_t)
typedef struct __attribute__((packed)){
    uint8_t keyVer;      // 1字节 密钥版本
    uint8_t keyData[16]; // 16字节 密钥数据（16hex）
		uint16_t crc16;
} KeyCfg_t;
typedef union __attribute__((packed)){
	KeyCfg_t keyCfg;
	uint8_t data[KEYCFG_CFG_LEN];
} KeyCfg_u;
extern KeyCfg_u keycfg;
//496F744D657465723230313830303031
//====================================================================
#define LOG_DAILY_LEN sizeof(FlowDataRecord_t)//历史数据长度
typedef struct __attribute__((packed))
{
    uint32_t time_bcd;   // 时间：时间戳
    uint32_t total_gas_std_h;  // 累计气量(标况)整数部分 4字节
    uint32_t total_gas_work_h; // 累计气量(工况)整数部分 4字节 
    uint16_t inst_flow_std;    // 瞬时流量(标况) 4字节 
    uint16_t inst_flow_work;   // 瞬时流量(工况) 4字节 
    uint16_t temp;  // 温度 x100 最高位 1代表负          
    uint16_t press; // 压力 x100        
    uint16_t  meter_sta;  // 表状态 
		uint16_t crc16;			//校验码
} FlowDataRecord_t;

typedef union{
	FlowDataRecord_t flow_t;
	uint8_t FlowData[LOG_DAILY_LEN];
} FlowDataSva;
//====================================================================
#define NET_SERVER_CFG_LEN  sizeof(NetServerCfg_t)
// 网络服务器配置（IP + 端口 + 校验）
typedef struct __attribute__((packed))
{
    uint8_t  ip[4];      // 4字节 IP地址 例：{192.168.1.1}
    uint16_t port;       // 端口号  例：8899
    uint16_t crc16;      // 2字节 校验码
} NetServerCfg_t;
typedef union __attribute__((packed)){
	NetServerCfg_t net;
	uint8_t data[NET_SERVER_CFG_LEN];
} NetServerCfg_u;
extern NetServerCfg_u netServerCfg;

//====================================================================
//阀控
#define VALVE_STATE_LEN  sizeof(ValveState_t)
typedef struct __attribute__((packed))
{
		uint8_t    	valve_state;  //阀门状态：11开阀，22普通关阀，33权限关阀,0X44阀门故障，
		uint8_t 		valcloTyp;//关阀类型
		uint16_t 		crc16;
} ValveState_t;
typedef union __attribute__((packed)){
	ValveState_t valveState;
	uint8_t data[VALVE_STATE_LEN];
}ValveState_u;
extern ValveState_u valveSt; 

//valveSt.valveState.valcloTyp
// 本地阀门控制 & 状态参数
#define VALVE_CTRL_LEN  sizeof(ValveCtrl_t)
typedef struct __attribute__((packed))
{
		uint8_t 		tcl_en;				//定时关阀使能，0不开启，1开启
		uint8_t 		forceOpenEn;	//强制开阀使能，0不开启，1开启
		uint16_t   	valve_on;//关阀门开启时间，
		uint16_t	 	valve_off;//关阀结束时间
		uint16_t 		crc16;
} ValveCtrl_t;
typedef union __attribute__((packed)){
	ValveCtrl_t valveCtrl;
	uint8_t data[VALVE_CTRL_LEN];
}ValveCtrl_u;
extern ValveCtrl_u valveCtrl; 
//====================================================================

//近一年月使用量
#define YEAR_MONTH_HIST_LEN  84

typedef struct __attribute__((packed)){
    uint32_t useVolume;
    uint8_t  year;
    uint8_t  month;
} MonthData_t;

typedef struct __attribute__((packed)){
    MonthData_t month[12];
} YearMonthHistory_t;

typedef union __attribute__((packed)){
    uint8_t yearLen[YEAR_MONTH_HIST_LEN];  // 
    struct __attribute__((packed)){       // 
        YearMonthHistory_t history;
				uint64_t startVol;//本月开始时的累积量（基准）//整数部分
        uint8_t writeIdx; //存储下标
        uint8_t count; //存储数量
        uint16_t crc16;
    } YearData;
} MonthHistoryMgr_t;
extern MonthHistoryMgr_t monthHistoryMar;
//monthHistoryMar.yearLen
void MonthHistory_ReadLatestFirst(MonthData_t out[12],const uint64_t volFlow);
//====================================================================
// APN 配置结构体（紧凑对齐，适合共享内存、存储、协议帧）
#define APN_CFG_LEN  sizeof(ApnCfg_t)
typedef struct __attribute__((packed)){
    uint8_t apnEn;      // 1字节 APN启用标志 1=启用 0=禁用
    char apn[30];    // 30字节 APN内容（ASC）
    char user[20];   // 20字节 用户名（ASC）
    char pwd[20];    // 20字节 密码（ASC）
		uint16_t crc16;
} ApnCfg_t;

typedef union __attribute__((packed)){
	ApnCfg_t apnCfg;
	uint8_t data[APN_CFG_LEN];
} ApnCfg_u;

extern ApnCfg_u APN;
//====================================================================
// 大流量关阀配置（紧凑对齐，低字节序存储）
#define HIGH_FLOW_CFG_LEN  sizeof(HighFlowCfg_t)
typedef struct __attribute__((packed)){
    uint32_t maxFlow;     // 2字节 最大流量 单位0.01m3，低字节在前
    uint8_t  closeEn;     // 1字节 大流量关阀标志 0=不关 1=关阀
		uint16_t crc16;
} HighFlowCfg_t;

typedef union __attribute__((packed)){
	HighFlowCfg_t highFlowCfg;
	uint8_t data[HIGH_FLOW_CFG_LEN];
} HighFlowCfg_u;
extern HighFlowCfg_u highFlow;
//====================================================================
// 长时间不用气自动关阀配置（紧凑对齐，可存共享内存/Flash）
#define NO_GAS_CFG_LEN  sizeof(NoGasCloseCfg_t)
typedef struct __attribute__((packed)){
    uint8_t enable;        // 不用气关阀使能 0=关闭 1=开启
    uint8_t triggerDays;   // 触发关阀天数（阈值）
    uint8_t currentDays;   // 当前已不用气天数
		uint16_t crc16;
} NoGasCloseCfg_t;

typedef union __attribute__((packed)){
	NoGasCloseCfg_t noGas;
	uint8_t data[NO_GAS_CFG_LEN];
} NoGasCloseCfg_u;
extern NoGasCloseCfg_u noGasCfg;
//====================================================================
// 数据上传配置（紧凑无对齐，可直接存共享内存/Flash）
#define UPLOAD_CFG_LEN  sizeof(UploadCfg_t)
typedef struct __attribute__((packed)){
    uint8_t  uploadMode;    // 数据上传方式  月1/日2/时3
		uint8_t uploadTime[3];    // 上传时间起始时间:日：时：分
    uint16_t uploadInterval;// 上传间隔日/时//分（根据单位定义）
		uint16_t staggerSec;  // 错峰时间（秒）
		uint16_t uploadMin;				//起始时分转换为分钟
		uint8_t  newDay;					//上传日；//月用	
		uint16_t crc16;
} UploadCfg_t;

typedef union __attribute__((packed)){
	UploadCfg_t uploadCfg;
	uint8_t data[UPLOAD_CFG_LEN];
} UploadCfg_u;
extern UploadCfg_u upload;
//====================================================================
// 冻结数据采集配置（紧凑对齐，适合共享内存/Flash）
#define FREEZE_CFG_LEN  sizeof(FreezeCfg_t)
typedef struct __attribute__((packed)){
    uint8_t  freezeType;      // 1字节 采集冻结数据的方式 月1/日2/时3/分4
    uint8_t  startTime[3];    // 3字节 BCD 冻结起始时间 日：时：分
    uint8_t  freezeInterval;  // 1字节 冻结间隔时间 日/时//分
		uint16_t freezeMin;				//起始时分转换为分钟
		uint8_t  newDay;					//采集日
		uint16_t crc16;
} FreezeCfg_t;


typedef union __attribute__((packed)){
	FreezeCfg_t freezeCfg;
	uint8_t data[FREEZE_CFG_LEN];
} FreezeCfg_u;
extern FreezeCfg_u freeze;
//====================================================================
// 开盖检测配置（紧凑无填充，适合共享内存/Flash）
#define COVER_DETECT_CFG_LEN  sizeof(CoverDetect_t)
typedef struct __attribute__((packed)){
    uint8_t authFlag;      // 1字节 授权标志 0=授权开盖 1=解除授权
    uint8_t valveFlag;     // 1字节 关阀标志 0=开盖关阀 1=开盖不关阀
    uint16_t authTime;     // 2字节 授权开盖时间（分钟）
	
		uint8_t authEn;					//授权使能，0未使能，1使能
		uint32_t fltTsStart;			//开始时间，秒时间戳
		uint16_t crc16;		
} CoverDetect_t;
typedef union __attribute__((packed)){
	CoverDetect_t coverCfg;
	uint8_t data[COVER_DETECT_CFG_LEN];
} CoverDetect_u;
extern CoverDetect_u covercfg;
//====================================================================
// 开阀漏气检测配置（紧凑无填充，可存共享内存/Flash）
#define VALVE_LEAK_CFG_LEN  sizeof(ValveLeakDetect_t)
typedef struct __attribute__((packed)){
		uint8_t  detectEn;		//使能：1，不使能：0;
		uint8_t	 detectSt;		// 1:开始，0结束
    uint8_t  detectTime;  // 1字节 检测时间（分钟）
    uint32_t threshold;   // 2字节 判断阈值（L/h）
		uint16_t crc16;
} ValveLeakDetect_t;
typedef union __attribute__((packed)){
	ValveLeakDetect_t valveLeakCfg;
	uint8_t data[VALVE_LEAK_CFG_LEN];
} ValveLeakDetect_u;
extern ValveLeakDetect_u valLeakfg;

//====================================================================
// 失联关阀配置
#define LOST_VALVE_T_LEN  sizeof(LostValve_t)
typedef struct __attribute__((packed)){
    uint8_t lostClsEn;     // 失联关阀使能 0=关闭 1=开启
    uint8_t lostDays;      // 触发关阀阈值天数
    uint8_t newLostDays;   // 当前已失联天数
		uint16_t crc16;				 //校验码
} LostValve_t;

typedef union __attribute__((packed)){
	LostValve_t lostValve;
	uint8_t data[LOST_VALVE_T_LEN];
} LostValve_u;

extern LostValve_u lostVal;
//====================================================================
//小流量关阀配置
#define LOW_FLOW_CFG_LEN  sizeof(LowFlowCfg_t)
typedef struct __attribute__((packed)){
    uint32_t lowFlowVal;  // 2字节 小流量值（3位小数，实际值 = 该值 / 1000.0）
    uint8_t  closeEn;     // 1字节 关阀启用 0=不启用 1=启用
		uint16_t crc16;
} LowFlowCfg_t;
typedef union __attribute__((packed)){
	LowFlowCfg_t lowFlowCfg;
	uint8_t data[LOW_FLOW_CFG_LEN];
} LowFlowCfg_u;
extern LowFlowCfg_u lowFlow;

//====================================================================
// 流量修正系数结构体 (紧凑对齐)
#define FLOW_CORR_LEN  sizeof(FlowCorrFactor_t)
typedef struct __attribute__((packed))
{
    uint8_t  enable;      // 修正使能 0=关闭 1=开启
    uint32_t  P[10];      // 修正系数 如 1.021012f (6位小数)
    uint32_t 	L[9];     // 预留，保证存储对齐
		uint32_t qusmMAX;				//最大流量点
		uint32_t paMAX;					//最大流量点修正系数
		uint8_t MAXjs;				//最大流量点位置	
		uint16_t crc16;
} FlowCorrFactor_t;

typedef union __attribute__((packed)){
	FlowCorrFactor_t flowCorr;
	uint8_t data[FLOW_CORR_LEN];
} FlowCorrFactor_u;
extern FlowCorrFactor_u flowCf;
//====================================================================
//上传冻结数据
#define NET_UPLOAD_FREE_LEN  sizeof(UploadFreeze_t)
typedef struct __attribute__((packed)) {
    uint16_t total;    // 存储总数
    uint16_t uploaded; // 已上传
    uint8_t unupload; // 未上传
    uint32_t lastTime; // 最新上传时间
    uint32_t addr;     // 未上传地址
	
	  uint8_t eventRecCount;  // 事件记录数量
    uint32_t eventRecAddr;   // 事件记录最新地址
	
		uint16_t crc16;
} UploadFreeze_t;

typedef union __attribute__((packed)){
	UploadFreeze_t uofree;
	uint8_t data[NET_UPLOAD_FREE_LEN];
} UploadFreeze_u;
extern UploadFreeze_u upLoad_f;


//====================================================================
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


#endif