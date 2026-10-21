#ifndef __EEP_SERVER_H__
#define __EEP_SERVER_H__
#include "stdbool.h"
#include "ddl.h"
#include "params_data.h"

/* ===========================================================================
 * 文件：eep_server.h
 * 作用：外部 EEPROM 的数据组织与读写业务 —— EEPROM 里各个参数块/历史记录区
 *       的地址分配，以及存参数、存事件、存冻结数据、读历史、固件 CRC 登记等接口。
 * 注意：本文件**只有一小部分函数在 eep_server.c 里有实现**，其余（尤其是
 *       saveEvent / MonthHistory_Push / fram_* / getEveAddr / EEPROM_FactoryReset
 *       / getTxCrc / Eeprom_Tx_CRC16 / Eeprom_Rx_CRC / rxBzw / txBzw 等）
 *       都在预编译库 v2.1\example\MDK\HC32L17X.lib 的 eep_server_bin.o 里，源码不可见。
 *
 * 地址表有两套，别混：
 *   *_BZ 结尾  —— "字节地址"版：每个字段按 2 字节粒度往下排（老版本/兼容用）
 *   不带的     —— "结构体长度"版：按各参数结构体的实际 sizeof 往下排（现用）
 * =========================================================================*/

/* 一条事件记录的字节数（事件码 + 时间等） */
#define EVENTERR_LEN 7

/* EEPROM 起始标志魔数：表示这块 EEPROM 已被本表初始化过 */
#define IDX_FLAG 0xABAC

/* 参数区起始地址 */
#define IDX_START_ADDR 0x0000U //开始地址


/* ===== 第一套：*_BZ 字节地址版（每项 2 字节递推） ===== */
#define MOD_DISMOUNT_TEST_STA_BZ	(IDX_START_ADDR)              /* 拆表检测状态 */
#define MOD_PARAM_DEVMODEL_BZ 		(MOD_DISMOUNT_TEST_STA_BZ+2)  /* 基表型号/生产配置 */
#define MOD_PARAM_ID_BZ 					(MOD_PARAM_DEVMODEL_BZ+2)     /* 表号 */
#define TM_CL_EN_BZ 							(MOD_PARAM_ID_BZ+2)           /* 时间校准使能 */
#define MOD_VALVE_STATUS_BZ				(TM_CL_EN_BZ+2)               /* 阀门状态 */
#define MOD_PARAM_IP_BZ 					(MOD_VALVE_STATUS_BZ+2)       /* 服务器 IP/端口 */
#define MOD_PCOMP_EN_BZ 					(MOD_PARAM_IP_BZ+2)           /* 压力补偿使能 */
#define MOD_LOST_VAL_BZ 					(MOD_PCOMP_EN_BZ+2)           /* 失联天数 */
#define MOD_APN_CFG_BZ 						(MOD_LOST_VAL_BZ+2)           /* APN 配置 */
#define MOD_LOW_FLOW_CFG_BZ 			(MOD_APN_CFG_BZ+2)            /* 小流量关阀配置 */
#define MOD_HIGH_FLOW_CFG_BZ			(MOD_LOW_FLOW_CFG_BZ+2)       /* 大流量关阀配置 */
#define MOD_NOGAS_CFG_BZ					(MOD_HIGH_FLOW_CFG_BZ+2)      /* 长时间不用气关阀配置 */
#define MOD_UPLOAD_CFG_BZ					(MOD_NOGAS_CFG_BZ+2)          /* 上传时间配置 */
#define MOD_FREEZE_CFG_BZ 				(MOD_UPLOAD_CFG_BZ+2)         /* 冻结参数配置 */
#define MOD_KEYCFG_CFG_BZ					(MOD_FREEZE_CFG_BZ+2)         /* 密钥参数配置 */
#define MOD_VALVE_LEAK_CFG_BZ 		(MOD_KEYCFG_CFG_BZ+2)         /* 泄漏报警关阀配置 */
#define MOD_COVER_DETECT_BZ 			(MOD_VALVE_LEAK_CFG_BZ+2)     /* 开盖检测配置 */
#define MOD_YEAR_MONTE_HIST_BZ 		(MOD_COVER_DETECT_BZ+2)       /* 近一年累积量（月历史） */
#define FLOW_CORR_ADDR_BZ		 			(MOD_YEAR_MONTE_HIST_BZ+2)    /* 流量修正系数 */
#define MOD_UPLOAD_FREE_BZ 				(FLOW_CORR_ADDR_BZ+2)         /* 上传冻结数据 */
#define MOD_VALVE_CTRL_BZ 				(MOD_UPLOAD_FREE_BZ+2)        /* 阀门控制数据 */
#define IDX_HOUR_ADDR_BZ   				(MOD_VALVE_CTRL_BZ +2)        /* 时历史记录区起始 */
#define IDX_DAY_ADDR_BZ   				(IDX_HOUR_ADDR_BZ+2)          /* 日历史记录区起始 */
#define IDX_MONTH_ADDR_BZ   			(IDX_DAY_ADDR_BZ+2)           /* 月历史记录区起始 */
#define IDX_EVENT_ADDR_BZ   			(IDX_MONTH_ADDR_BZ+2)         /* 事件记录区起始 */


/* 第一套地址表的结束位置 */
#define MOD_BZ_END								(IDX_EVENT_ADDR_BZ)									



/* ===== 第二套：按结构体实际长度递推的地址版（当前在用） ===== */
#define MOD_PARAM_TIME_BZ 				(IDX_EVENT_ADDR_BZ+2)         /* 参数区"时间"字段 */
#define MOD_CRC_ADDR_BZ								(MOD_PARAM_TIME_BZ+2)         /* ★ 固件 CRC 登记标记（2 字节，存 crcBz=0x6825） */
#define MOD_CRC_ADDR									(MOD_CRC_ADDR_BZ+2)           /* ★ 固件 CRC 值（2 字节，小端） */

#define MOD_PARAM_DEVMODEL				(MOD_CRC_ADDR+2)              /* 基表型号/生产配置 */
#define MOD_PARAM_ID							(MOD_PARAM_DEVMODEL+4)        /* 表号（7 字节） */
#define TM_CL_EN									(MOD_PARAM_ID+9)              /* 时间校准使能 */
#define MOD_VALVE_STATUS					(TM_CL_EN+7)                  /* 阀门状态 */

#define MOD_PARAM_TIME 				(MOD_VALVE_STATUS+VALVE_STATE_LEN) /* 参数区时间 */
#define MOD_PARAM_IP 				(MOD_PARAM_TIME+4)                 /* 服务器 IP/端口 */

#define MOD_PCOMP_EN		 				(MOD_PARAM_IP+NET_SERVER_CFG_LEN) /* 压力补偿使能 */

#define MOD_LOST_VAL 						(MOD_PCOMP_EN+3)                   /* 失联天数 */

#define MOD_APN_CFG 						(MOD_LOST_VAL+LOST_VALVE_T_LEN)    /* APN 配置 */


#define MOD_LOW_FLOW_CFG 						(MOD_APN_CFG+APN_CFG_LEN)          /* 小流量关阀配置 */


#define MOD_HIGH_FLOW_CFG 						(MOD_LOW_FLOW_CFG+LOW_FLOW_CFG_LEN) /* 大流量关阀配置 */

#define MOD_NOGAS_CFG										(MOD_HIGH_FLOW_CFG+HIGH_FLOW_CFG_LEN) /* 长时间不用气配置 */
#define MOD_UPLOAD_CFG						 	  (MOD_NOGAS_CFG+NO_GAS_CFG_LEN)        /* 上传时间配置 */


#define MOD_FREEZE_CFG 							(MOD_UPLOAD_CFG+UPLOAD_CFG_LEN)       /* 冻结参数配置 */


#define MOD_KEYCFG_CFG  						(MOD_FREEZE_CFG+FREEZE_CFG_LEN)       /* 密钥参数配置 */


#define MOD_VALVE_LEAK_CFG    							(MOD_KEYCFG_CFG+KEYCFG_CFG_LEN)  /* 泄漏报警关阀配置 */


#define MOD_COVER_DETECT 									(MOD_VALVE_LEAK_CFG+VALVE_LEAK_CFG_LEN) /* 开盖检测配置 */


#define MOD_YEAR_MONTE_HIST 							(MOD_COVER_DETECT+COVER_DETECT_CFG_LEN) /* 近一年累积量区 */
#define FLOW_CORR_ADDR		 							(MOD_YEAR_MONTE_HIST+YEAR_MONTH_HIST_LEN) /* 流量修正系数 */
#define MOD_UPLOAD_FREE 							(FLOW_CORR_ADDR+FLOW_CORR_LEN)            /* 上传冻结数据 */
#define MOD_VALVE_CTRL									(MOD_UPLOAD_FREE+NET_UPLOAD_FREE_LEN)     /* 阀门控制数据 */
#define MOD_PARAM_END 							(MOD_VALVE_CTRL+VALVE_CTRL_LEN)           /* 参数区结束位置 */

/* 各类历史记录区的起始地址 */
#define IDX_HOUR_ADDR   	(MOD_PARAM_END+1)   /* 时历史记录索引 */


#define IDX_DAY_ADDR   		(IDX_HOUR_ADDR+LOG_HOUT_LEN)   /* 日历史记录索引 */


#define IDX_MONTH_ADDR   	(IDX_DAY_ADDR+LOG_HOUT_LEN)   /* 月历史记录索引 */


#define IDX_EVENT_ADDR   	(IDX_MONTH_ADDR+LOG_HOUT_LEN)   /* 事件记录索引 */

/* ---- 时历史记录区（每小时一条，最多 2161 条，约 3 个月）---- */
#define ADDR_HIST_HOUR_MAX	2161UL	
#define ADDR_HIST_HOUR      (IDX_EVENT_ADDR+LOG_HOUT_LEN)  
#define ADDR_HIST_HOUR_END  (ADDR_HIST_HOUR+(ADDR_HIST_HOUR_MAX*LOG_DAILY_LEN))

/* ---- 日历史记录区（每天一条，最多 181 条，约半年）---- */
#define ADDR_HIST_DAY_MAX		181UL  
#define ADDR_HIST_DAY       (ADDR_HIST_HOUR_END+1)   
#define ADDR_HIST_DAY_END		(ADDR_HIST_DAY+(ADDR_HIST_DAY_MAX*LOG_DAILY_LEN))

/* ---- 月历史记录区（每月一条，最多 255 条）---- */
#define ADDR_MONTH_DAY_MAX		255UL  
#define ADDR_MONTH_DAY       (ADDR_HIST_DAY_END+1)    
#define ADDR_MONTH_DAY_END		(ADDR_MONTH_DAY+(ADDR_MONTH_DAY_MAX*LOG_DAILY_LEN))

/* ---- 事件记录区（最多 300 条，每条 EVENTERR_LEN=7 字节）---- */
#define ADDR_EVENT_MONTH_MAX 300UL  
#define ADDR_EVENT_MONTH     (ADDR_MONTH_DAY_END+1)    
#define ADDR_EVENT_MONTH_END (ADDR_EVENT_MONTH +(ADDR_EVENT_MONTH_MAX*EVENTERR_LEN))


/* 阀门状态变化回调类型，val = 新的阀门状态（0=开 1=关） */
typedef void (*drv_valve_st_t)(uint8_t val);
/* 注册上面的回调（callbackInit() 里注册一次） */
void drv_valve_st_register_cb(drv_valve_st_t cb);

/* 把当前用气量写进"流量数据"存储区（周期性调用，防掉电丢数据）
 * 返回 true=写入成功 */
bool Eeprom_TxStore_flow(void);
/* 按命令号存一个参数块到 EEPROM（cmd 为 EEPROM_ITEM_xxx 枚举，见 params_data.h）
 * 返回 true=写入并回读校验成功 */
bool Eeprom_Store(uint8_t cmd);
/* 记一条事件日志到事件记录区
 * errCode : 事件码（见 err_server.h 的 EventAlarm_e）
 * 返回 true=写入成功       [实现位于库 eep_server_bin.o] */
bool saveEvent(uint8_t errCode);
/* 在历史记录区里找"结束时刻 = endTime"那一条的地址
 * js      : 记录类型（区分时/日/月/事件区）
 * endTime : 目标结束时间
 * outAddr : 输出，找到的记录地址
 * 返回 记录下标/0 表示没找到      [库实现] */
uint8_t fram_find_end_addr(uint8_t js, uint32_t endTime, uint32_t *outAddr);
/* 把某个月的累积量压入"近一年月历史"区（跨月/日期确认时调用）
 * time    : 年月（十六进制形式）
 * volFlow : 该月累积用量       [库实现] */
void MonthHistory_Push(const uint8_t time[2],const uint64_t volFlow);
/* 按时间范围读一批流量数据（冻结数据/历史数据上报用）
 * js                   : 记录类型
 * addr                 : 输入输出，起始地址 / 返回下一条地址
 * startTime, endTime   : 时间范围
 * tempFlow             : 输出，读到的数据
 * 返回 读到的条数（0=没有）      [库实现] */
uint8_t fram_RX_by_time_range(const uint8_t js,uint32_t *addr, uint32_t startTime, uint32_t endTime, FlowDataSva *tempFlow);
/* 读一条冻结数据
 * addr      : 输入输出，地址游标
 * flow_data : 输出，冻结数据内容
 * 返回 true=读到了，false=读完了      [库实现] */
bool readFreezeData(uint32_t *addr,FlowDataSva *flow_data);
/* 读一条事件记录
 * addr    : 事件记录地址
 * errCode : 输出，事件码等内容（6 字节）
 * 返回 true=读到有效记录      [库实现] */
bool read_saveEvent(uint32_t addr,uint8_t errCode[6]);
/* 取事件记录区当前写入地址（写指针）      [库实现] */
uint32_t getEveAddr(void);
/* 取当前记录写入地址（通用游标）      [库实现] */
uint32_t retAddr(void);
/* 从 EEPROM 读取全部参数（型号/表号/上传/冻结/密钥/阀门等）
 * 返回 0 或错误提示的 LCD 码
 * ★ 注意：库里的这个函数是**空桩**（只有 MOVS r0,#0; BX lr 共 4 字节），
 *         永远返回 0，也就是参数根本没被加载过！ */
uint8_t EEPROM_ReadParam(void); //参数读取
/* 恢复出厂设置：把所有参数写成默认值并重算各块的 crc16 写回 EEPROM
 * 返回 true=成功       [库实现]
 * ?? 生产检测流程 facNum==5 会调用它，测阀时注意别误触发把参数清空。 */
bool EEPROM_FactoryReset(void) ;
/* 记录一次"拆表"事件到 EEPROM
 * 返回 true=成功       [库实现] */
bool Eeprom_Tx_Dismount(void);
/* 登记固件 CRC：先把魔数 crcBz(0x6825) 写 EEPROM 0x34，再把 crc 小端写 0x36
 * 返回 true=成功       [库实现]
 * 调用者：Firmware_CrcInit()（只在"尚未登记"时调用一次） */
bool Eeprom_Tx_CRC16(uint16_t crc);
/* 查询固件 CRC 是否已经登记过
 * 返回 true = EEPROM 0x34 里等于魔数 0x6825（已登记），false = 未登记
 * [库实现] 本质是：读 0x34 两字节，返回 (值 == crcBz) */
bool getTxCrc(void);
/* 读 EEPROM 0x36 里登记的固件 CRC 值（初值 0xFFFF）      [库实现] */
uint16_t Eeprom_Rx_CRC(void);
/* 读 EEPROM 某地址处数据块的"本块有效标志"
 * addr    : 块起始地址
 * 返回 true=该块数据有效      [库实现] */
bool rxBzw(uint32_t addr);
/* 写 EEPROM 某地址处数据块的"本块有效标志"
 * addr    : 块起始地址
 * 返回 true=写成功      [库实现] */
bool txBzw(uint32_t addr);
#endif
