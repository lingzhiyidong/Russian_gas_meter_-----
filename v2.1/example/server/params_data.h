#ifndef __PARAMS_DATA_H__
#define __PARAMS_DATA_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：params_data.h
 * 作用：**整机所有可存盘参数的数据结构定义** —— 每个参数块的字段、长度、
 *       以及 EEPROM 存储项索引枚举。
 * 统一规律：
 *   1) 每个参数块都是 __attribute__((packed)) 紧凑结构，末尾带一个 uint16_t crc16；
 *   2) 每块都配一个同名 union（x_x + uint8_t data[xxx_LEN]），方便整块读写 EEPROM；
 *   3) 长度宏一律用 sizeof(结构体)，改字段会自动跟着变；
 *   4) 全局变量都在 params_data.c 里定义（.bss 段），由 EEPROM_ReadParam() 负责加载
 *      —— 但注意库里那个函数是空桩，实际不会加载任何参数。
 * =========================================================================*/

//====================================================================
/* EEPROM 存储项索引：Eeprom_Store(cmd) 的 cmd 参数就是这里的枚举值，
 * 决定要存哪一块参数（各块在 EEPROM 里的实际地址见 eep_server.h 的 MOD_xxx 宏） */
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
/* 表号（设备唯一 ID）的字节数，与 serial_id[] 长度对应 */
#define DEVICE_ID_LEN 7U  //表号位数
/* 设备基础信息（全局实例 g_dev_info，.data 段，EEPROM 里 MOD_PARAM_DEVMODEL 那块）
 * 注意：g_dev_info.CRC16 这个字段除了正常的参数校验外，还被
 *       Firmware_CrcCheck() 借用来存放"从 EEPROM 读出的固件 CRC 值"。 */
typedef struct __attribute__ ((packed)){
    uint8_t  	model;      // 表端型号，         /* 基表型号，取值见 MeterModel_e */
		uint8_t		baseMeterCfg;//生产配置        /* 生产配置（工况/标况模式等） */
		uint8_t 	enPComp; //压力补偿 0=无，1=补偿
    uint16_t  sw_ver;     // 软件版本，如 "V1.2.3"   /* 软件版本号（×100，300 表示 3.0.0） */
		uint16_t 	CRC16;                            /* 本块参数的 CRC16（也被固件 CRC 校验借用） */
    uint8_t  	serial_id[DEVICE_ID_LEN];    // 序列号/表号  /* 表号，BCD 格式，7 字节 */
    char 			prod_date[13];     // 编辑日期，格式：YYYYMMDD 或 距某基准日的天数
} mod_dev_p;

/* 上面这个结构的全局实例（在 params_data.c 里定义，.data 段，27 字节） */
extern mod_dev_p g_dev_info; 
//g_dev_info.CRC16
//====================================================================
// 密钥配置（加密参数，紧凑对齐，可存共享内存/Flash）
/* 密钥参数块的字节长度（自动 = 结构体大小） */
#define KEYCFG_CFG_LEN  sizeof(KeyCfg_t)
/* 通讯报文加解密用的密钥配置（AES-128：keyVer 版本 + 16 字节密钥 + CRC16） */
typedef struct __attribute__((packed)){
    uint8_t keyVer;      // 1字节 密钥版本
    uint8_t keyData[16]; // 16字节 密钥数据（16hex）
		uint16_t crc16;                  /* 本块 CRC16 */
} KeyCfg_t;
/* 字节数组 <-> 结构体 的联合访问形式，方便整块读写 EEPROM */
typedef union __attribute__((packed)){
	KeyCfg_t keyCfg;
	uint8_t data[KEYCFG_CFG_LEN];
} KeyCfg_u;
/* 上面这个联合的全局实例（在 params_data.c 里定义，.data 段） */
extern KeyCfg_u keycfg;
//496F744D657465723230313830303031
//====================================================================
/* 一条历史/冻结数据记录的字节长度（自动 = 结构体大小） */
#define LOG_DAILY_LEN sizeof(FlowDataRecord_t)//历史数据长度
/* 一条流量数据记录：时/日/月历史区和冻结数据区都用这个格式 */
typedef struct __attribute__((packed))
{
    uint32_t time_bcd;   // 时间：时间戳                    /* 记录时刻的 Unix 时间戳 */
    uint32_t total_gas_std_h;  // 累计气量(标况)整数部分 4字节  /* 标况累积量整数部分 */
    uint32_t total_gas_work_h; // 累计气量(工况)整数部分 4字节  /* 工况累积量整数部分 */
    uint16_t inst_flow_std;    // 瞬时流量(标况) 4字节          /* 标况瞬时流量（0.01L/h） */
    uint16_t inst_flow_work;   // 瞬时流量(工况) 4字节          /* 工况瞬时流量（0.01L/h） */
    uint16_t temp;  // 温度 x100 最高位 1代表负                 /* 温度 ×100，最高位为符号位 */
    uint16_t press; // 压力 x100                               /* 压力 ×100 */
    uint16_t  meter_sta;  // 表状态                         /* 记录当时的表状态字（ZT1_xxx 位） */
		uint16_t crc16;			//校验码                    /* 本条记录的 CRC16 */
} FlowDataRecord_t;

/* 字节数组 <-> 记录结构体 的联合访问形式 */
typedef union{
	FlowDataRecord_t flow_t;
	uint8_t FlowData[LOG_DAILY_LEN];
} FlowDataSva;
//====================================================================
/* 网络服务器配置的字节长度（自动 = 结构体大小） */
#define NET_SERVER_CFG_LEN  sizeof(NetServerCfg_t)
// 网络服务器配置（IP + 端口 + 校验）
typedef struct __attribute__((packed))
{
    uint8_t  ip[4];      // 4字节 IP地址 例：{192.168.1.1}
    uint16_t port;       // 端口号  例：8899
    uint16_t crc16;      // 2字节 校验码
} NetServerCfg_t;
/* 字节数组 <-> 结构体 的联合访问形式 */
typedef union __attribute__((packed)){
	NetServerCfg_t net;
	uint8_t data[NET_SERVER_CFG_LEN];
} NetServerCfg_u;
/* 上面这个联合的全局实例（在 params_data.c 里定义） */
extern NetServerCfg_u netServerCfg;

//====================================================================
//阀控
/* 阀门状态块的字节长度（自动 = 结构体大小） */
#define VALVE_STATE_LEN  sizeof(ValveState_t)
/* 阀门状态参数（全局实例 valveSt） */
typedef struct __attribute__((packed))
{
		uint8_t    	valve_state;  //阀门状态：11开阀，22普通关阀，33权限关阀,0X44阀门故障，  /* 0x11/0x22/0x33/0x44 */
		uint8_t 		valcloTyp;//关阀类型   /* 关阀原因类型（远程/低电/泄漏/按键……） */
		uint16_t 		crc16;                /* 本块 CRC16 */
} ValveState_t;
/* 字节数组 <-> 结构体 的联合访问形式 */
typedef union __attribute__((packed)){
	ValveState_t valveState;
	uint8_t data[VALVE_STATE_LEN];
}ValveState_u;
/* 上面这个联合的全局实例（在 params_data.c 里定义）
 * ?? 注意：EEPROM_ReadParam() 是空桩，所以 valve_state 上电后一直是 0，
 *    而库里 cmd_logicJudge 判阀门动作要求它是 0x11/0x22/0x33 —— 这正解释了
 *    "正常运行中阀门永远不会被驱动"的现象。 */
extern ValveState_u valveSt; 

//valveSt.valveState.valcloTyp
// 本地阀门控制 & 状态参数
/* 阀门控制参数块的字节长度（自动 = 结构体大小） */
#define VALVE_CTRL_LEN  sizeof(ValveCtrl_t)
/* 定时关阀 / 强制开阀 等本地控制参数（全局实例 valveCtrl） */
typedef struct __attribute__((packed))
{
		uint8_t 		tcl_en;				//定时关阀使能，0不开启，1开启
		uint8_t 		forceOpenEn;	//强制开阀使能，0不开启，1开启
		uint16_t   	valve_on;//关阀门开启时间，       /* 定时开阀时刻（分钟） */
		uint16_t	 	valve_off;//关阀结束时间          /* 定时关阀时刻（分钟） */
		uint16_t 		crc16;                      /* 本块 CRC16 */
} ValveCtrl_t;
/* 字节数组 <-> 结构体 的联合访问形式 */
typedef union __attribute__((packed)){
	ValveCtrl_t valveCtrl;
	uint8_t data[VALVE_CTRL_LEN];
}ValveCtrl_u;
/* 上面这个联合的全局实例（在 params_data.c 里定义） */
extern ValveCtrl_u valveCtrl; 
//====================================================================

//近一年月使用量
/* "近一年月用量"整块的字节长度（固定 84，不随结构体变化） */
#define YEAR_MONTH_HIST_LEN  84

/* 单个月份的用量记录 */
typedef struct __attribute__((packed)){
    uint32_t useVolume;              /* 该月用气量 */
    uint8_t  year;                   /* 年（十六进制数值形式） */
    uint8_t  month;                  /* 月（十六进制数值形式） */
} MonthData_t;

/* 12 个月的记录数组（一个月一条） */
typedef struct __attribute__((packed)){
    MonthData_t month[12];
} YearMonthHistory_t;

/* 月历史管理块：12 个月的记录 + 本月基准累积量 + 写指针 + 条数 + CRC */
typedef union __attribute__((packed)){
    uint8_t yearLen[YEAR_MONTH_HIST_LEN];  // 
    struct __attribute__((packed)){       // 
        YearMonthHistory_t history;              /* 12 个月的用量记录 */
				uint64_t startVol;//本月开始时的累积量（基准）//整数部分  /* 滚动计算月用量的基准值 */
        uint8_t writeIdx; //存储下标              /* 环形缓冲写指针 */
        uint8_t count; //存储数量                 /* 已记录月份数（最多 12） */
        uint16_t crc16;                           /* 本块 CRC16 */
    } YearData;
} MonthHistoryMgr_t;
/* 上面这个联合的全局实例（在 params_data.c 里定义） */
extern MonthHistoryMgr_t monthHistoryMar;
//monthHistoryMar.yearLen
/* 从"近一年月历史"里读取最近 12 个月的用量，输出到 out[]（最近的排前面）
 * volFlow : 当前累积量，用来算"本月尚未归档的那部分" */
void MonthHistory_ReadLatestFirst(MonthData_t out[12],const uint64_t volFlow);
//====================================================================
// APN 配置结构体（紧凑对齐，适合共享内存、存储、协议帧）
/* APN 配置块的字节长度（自动 = 结构体大小） */
#define APN_CFG_LEN  sizeof(ApnCfg_t)
/* 物联网卡 APN 参数（全局实例 APN） */
typedef struct __attribute__((packed)){
    uint8_t apnEn;      // 1字节 APN启用标志 1=启用 0=禁用
    char apn[30];    // 30字节 APN内容（ASC）          /* APN 名称字符串 */
    char user[20];   // 20字节 用户名（ASC）           /* 拨号用户名 */
    char pwd[20];    // 20字节 密码（ASC）             /* 拨号密码 */
		uint16_t crc16;                               /* 本块 CRC16 */
} ApnCfg_t;

/* 字节数组 <-> 结构体 的联合访问形式 */
typedef union __attribute__((packed)){
	ApnCfg_t apnCfg;
	uint8_t data[APN_CFG_LEN];
} ApnCfg_u;

/* 上面这个联合的全局实例（在 params_data.c 里定义） */
extern ApnCfg_u APN;
//====================================================================
// 大流量关阀配置（紧凑对齐，低字节序存储）
/* 大流量关阀配置块的字节长度（自动 = 结构体大小） */
#define HIGH_FLOW_CFG_LEN  sizeof(HighFlowCfg_t)
/* 大流量关阀参数（全局实例 highFlow） */
typedef struct __attribute__((packed)){
    uint32_t maxFlow;     // 2字节 最大流量 单位0.01m3，低字节在前  /* 大流量阈值 */
    uint8_t  closeEn;     // 1字节 大流量关阀标志 0=不关 1=关阀
		uint16_t crc16;                               /* 本块 CRC16 */
} HighFlowCfg_t;

/* 字节数组 <-> 结构体 的联合访问形式 */
typedef union __attribute__((packed)){
	HighFlowCfg_t highFlowCfg;
	uint8_t data[HIGH_FLOW_CFG_LEN];
} HighFlowCfg_u;
/* 上面这个联合的全局实例（在 params_data.c 里定义） */
extern HighFlowCfg_u highFlow;
//====================================================================
// 长时间不用气自动关阀配置（紧凑对齐，可存共享内存/Flash）
/* 长时间不用气关阀配置块的字节长度（自动 = 结构体大小） */
#define NO_GAS_CFG_LEN  sizeof(NoGasCloseCfg_t)
/* 长时间不用气自动关阀参数（全局实例 noGasCfg） */
typedef struct __attribute__((packed)){
    uint8_t enable;        // 不用气关阀使能 0=关闭 1=开启
    uint8_t triggerDays;   // 触发关阀天数（阈值）
    uint8_t currentDays;   // 当前已不用气天数     /* 运行时累加，达到阈值就关阀 */
		uint16_t crc16;                            /* 本块 CRC16 */
} NoGasCloseCfg_t;

/* 字节数组 <-> 结构体 的联合访问形式 */
typedef union __attribute__((packed)){
	NoGasCloseCfg_t noGas;
	uint8_t data[NO_GAS_CFG_LEN];
} NoGasCloseCfg_u;
/* 上面这个联合的全局实例（在 params_data.c 里定义） */
extern NoGasCloseCfg_u noGasCfg;
//====================================================================
// 数据上传配置（紧凑无对齐，可直接存共享内存/Flash）
/* 上传配置块的字节长度（自动 = 结构体大小） */
#define UPLOAD_CFG_LEN  sizeof(UploadCfg_t)
/* 数据上报时间计划（全局实例 upload）：按月/日/时定期上传 */
typedef struct __attribute__((packed)){
    uint8_t  uploadMode;    // 数据上传方式  月1/日2/时3       /* 1=月 2=日 3=时 */
		uint8_t uploadTime[3];    // 上传时间起始时间:日：时：分  /* BCD：日/时/分 */
    uint16_t uploadInterval;// 上传间隔日/时//分（根据单位定义） /* 间隔值，单位随 uploadMode */
		uint16_t staggerSec;  // 错峰时间（秒）                   /* 随机的错峰偏移，避免集中上报 */
		uint16_t uploadMin;				//起始时分转换为分钟     /* 方便比较的"当天第几分钟" */
		uint8_t  newDay;					//上传日；//月用          /* 月模式下用的日期 */
		uint16_t crc16;                                  /* 本块 CRC16 */
} UploadCfg_t;

/* 字节数组 <-> 结构体 的联合访问形式 */
typedef union __attribute__((packed)){
	UploadCfg_t uploadCfg;
	uint8_t data[UPLOAD_CFG_LEN];
} UploadCfg_u;
/* 上面这个联合的全局实例（在 params_data.c 里定义） */
extern UploadCfg_u upload;
//====================================================================
// 冻结数据采集配置（紧凑对齐，适合共享内存/Flash）
/* 冻结参数配置块的字节长度（自动 = 结构体大小） */
#define FREEZE_CFG_LEN  sizeof(FreezeCfg_t)
/* 冻结（定时快照）采集计划（全局实例 freeze） */
typedef struct __attribute__((packed)){
    uint8_t  freezeType;      // 1字节 采集冻结数据的方式 月1/日2/时3/分4
    uint8_t  startTime[3];    // 3字节 BCD 冻结起始时间 日：时：分
    uint8_t  freezeInterval;  // 1字节 冻结间隔时间 日/时//分
		uint16_t freezeMin;				//起始时分转换为分钟     /* 方便比较的"当天第几分钟" */
		uint8_t  newDay;					//采集日                  /* 月模式下用的日期 */
		uint16_t crc16;                                  /* 本块 CRC16 */
} FreezeCfg_t;


/* 字节数组 <-> 结构体 的联合访问形式 */
typedef union __attribute__((packed)){
	FreezeCfg_t freezeCfg;
	uint8_t data[FREEZE_CFG_LEN];
} FreezeCfg_u;
/* 上面这个联合的全局实例（在 params_data.c 里定义） */
extern FreezeCfg_u freeze;
//====================================================================
// 开盖检测配置（紧凑无填充，适合共享内存/Flash）
/* 开盖检测配置块的字节长度（自动 = 结构体大小） */
#define COVER_DETECT_CFG_LEN  sizeof(CoverDetect_t)
/* 开盖检测参数（全局实例 covercfg）
 * 注意 covercfg.valveFlag 决定"开盖是否关阀"，authFlag/authEn 决定授权开盖。 */
typedef struct __attribute__((packed)){
    uint8_t authFlag;      // 1字节 授权标志 0=授权开盖 1=解除授权
    uint8_t valveFlag;     // 1字节 关阀标志 0=开盖关阀 1=开盖不关阀
    uint16_t authTime;     // 2字节 授权开盖时间（分钟）      /* 授权有效期，单位分钟 */
	
		uint8_t authEn;					//授权使能，0未使能，1使能
		uint32_t fltTsStart;			//开始时间，秒时间戳      /* 授权起始时刻的 Unix 时间戳 */
		uint16_t crc16;		                              /* 本块 CRC16 */
} CoverDetect_t;
/* 字节数组 <-> 结构体 的联合访问形式 */
typedef union __attribute__((packed)){
	CoverDetect_t coverCfg;
	uint8_t data[COVER_DETECT_CFG_LEN];
} CoverDetect_u;
/* 上面这个联合的全局实例（在 params_data.c 里定义） */
extern CoverDetect_u covercfg;
//====================================================================
// 开阀漏气检测配置（紧凑无填充，可存共享内存/Flash）
/* 漏气检测配置块的字节长度（自动 = 结构体大小） */
#define VALVE_LEAK_CFG_LEN  sizeof(ValveLeakDetect_t)
/* 开阀后漏气检测参数（全局实例 valLeakfg） */
typedef struct __attribute__((packed)){
		uint8_t  detectEn;		//使能：1，不使能：0;
		uint8_t	 detectSt;		// 1:开始，0结束           /* 检测流程状态 */
    uint8_t  detectTime;  // 1字节 检测时间（分钟）          /* 检测持续时长 */
    uint32_t threshold;   // 2字节 判断阈值（L/h）           /* 判定漏气的流量阈值 */
		uint16_t crc16;                                    /* 本块 CRC16 */
} ValveLeakDetect_t;
/* 字节数组 <-> 结构体 的联合访问形式 */
typedef union __attribute__((packed)){
	ValveLeakDetect_t valveLeakCfg;
	uint8_t data[VALVE_LEAK_CFG_LEN];
} ValveLeakDetect_u;
/* 上面这个联合的全局实例（在 params_data.c 里定义） */
extern ValveLeakDetect_u valLeakfg;

//====================================================================
// 失联关阀配置
/* 失联关阀配置块的字节长度（自动 = 结构体大小） */
#define LOST_VALVE_T_LEN  sizeof(LostValve_t)
/* 长时间不上传（失联）自动关阀参数（全局实例 lostVal） */
typedef struct __attribute__((packed)){
    uint8_t lostClsEn;     // 失联关阀使能 0=关闭 1=开启
    uint8_t lostDays;      // 触发关阀阈值天数
    uint8_t newLostDays;   // 当前已失联天数            /* 运行时累加 */
		uint16_t crc16;				 //校验码              /* 本块 CRC16 */
} LostValve_t;

/* 字节数组 <-> 结构体 的联合访问形式 */
typedef union __attribute__((packed)){
	LostValve_t lostValve;
	uint8_t data[LOST_VALVE_T_LEN];
} LostValve_u;

/* 上面这个联合的全局实例（在 params_data.c 里定义） */
extern LostValve_u lostVal;
//====================================================================
//小流量关阀配置
/* 小流量关阀配置块的字节长度（自动 = 结构体大小） */
#define LOW_FLOW_CFG_LEN  sizeof(LowFlowCfg_t)
/* 小流量（微漏）关阀参数（全局实例 lowFlow） */
typedef struct __attribute__((packed)){
    uint32_t lowFlowVal;  // 2字节 小流量值（3位小数，实际值 = 该值 / 1000.0）
    uint8_t  closeEn;     // 1字节 关阀启用 0=不启用 1=启用
		uint16_t crc16;                            /* 本块 CRC16 */
} LowFlowCfg_t;
/* 字节数组 <-> 结构体 的联合访问形式 */
typedef union __attribute__((packed)){
	LowFlowCfg_t lowFlowCfg;
	uint8_t data[LOW_FLOW_CFG_LEN];
} LowFlowCfg_u;
/* 上面这个联合的全局实例（在 params_data.c 里定义） */
extern LowFlowCfg_u lowFlow;

//====================================================================
// 流量修正系数结构体 (紧凑对齐)
/* 流量修正系数块的字节长度（自动 = 结构体大小） */
#define FLOW_CORR_LEN  sizeof(FlowCorrFactor_t)
/* 分段流量修正曲线（全局实例 flowCf）：按流量点分段修正计量结果 */
typedef struct __attribute__((packed))
{
    uint8_t  enable;      // 修正使能 0=关闭 1=开启
    uint32_t  P[10];      // 修正系数 如 1.021012f (6位小数)   /* 各流量点的修正系数（整数表示的小数） */
    uint32_t 	L[9];     // 预留，保证存储对齐                 /* 预留 */
		uint32_t qusmMAX;				//最大流量点                   /* 曲线最大流量点 */
		uint32_t paMAX;					//最大流量点修正系数           /* 最大流量点对应的系数 */
		uint8_t MAXjs;				//最大流量点位置	                     /* 最大流量点在 P[]/L[] 里的下标 */
		uint16_t crc16;                                  /* 本块 CRC16 */
} FlowCorrFactor_t;

/* 字节数组 <-> 结构体 的联合访问形式 */
typedef union __attribute__((packed)){
	FlowCorrFactor_t flowCorr;
	uint8_t data[FLOW_CORR_LEN];
} FlowCorrFactor_u;
/* 上面这个联合的全局实例（在 params_data.c 里定义） */
extern FlowCorrFactor_u flowCf;
//====================================================================
//上传冻结数据
/* 上传进度块的字节长度（自动 = 结构体大小） */
#define NET_UPLOAD_FREE_LEN  sizeof(UploadFreeze_t)
/* 冻结数据/事件记录的上传进度（全局实例 upLoad_f）
 * 断点续传就靠它：记录已上传到哪一条、下一条地址是多少。 */
typedef struct __attribute__((packed)) {
    uint16_t total;    // 存储总数                 /* 冻结数据总条数 */
    uint16_t uploaded; // 已上传                   /* 已上传条数 */
    uint8_t unupload; // 未上传                    /* 未上传条数 */
    uint32_t lastTime; // 最新上传时间             /* 上次成功上传的时间戳 */
    uint32_t addr;     // 未上传地址               /* 下一条待上传记录的地址（断点续传游标） */
	
	  uint8_t eventRecCount;  // 事件记录数量     /* 事件记录条数 */
    uint32_t eventRecAddr;   // 事件记录最新地址 /* 事件记录区的写指针 */
	
		uint16_t crc16;                            /* 本块 CRC16 */
} UploadFreeze_t;

/* 字节数组 <-> 结构体 的联合访问形式 */
typedef union __attribute__((packed)){
	UploadFreeze_t uofree;
	uint8_t data[NET_UPLOAD_FREE_LEN];
} UploadFreeze_u;
/* 上面这个联合的全局实例（在 params_data.c 里定义） */
extern UploadFreeze_u upLoad_f;


//====================================================================
/* 基表公称流量型号（G1.6 ~ G40），决定 app/umu_ap.c 里 u_devp[] 的换算系数 */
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


#endif
