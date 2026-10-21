#ifndef __COMM_HT_SERVER_H__
#define __COMM_HT_SERVER_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：comm_ht_server.h
 * 作用：**上位机/服务器通讯协议层** —— 联网状态机枚举、AT 指令步骤枚举、
 *       收发上下文 upCom、以及命令码分发的入口 Up_Command()。
 * 协议要点（命令码分发表 CmdTable_up 在库 comm_ht_server.o 里，共 40 项）：
 *   帧头 0x68 的普通帧：命令码取帧内第 19 字节（偏移 0x12）
 *   帧头 0xAB 的掌机帧（68 E1 A1 ...）：命令码取帧内第 10 字节（偏移 0x09）
 *   帧头 0xA8 的帧：走另一套 Parse_A8 解析
 *   CRC16 校验覆盖帧前 len-3 字节，CRC 低字节在前，末字节为帧尾 0x16
 * 实现说明：本文件只是声明，实际代码在预编译库 comm_ht_server.o / host_pc_ht_server.o 里。
 * =========================================================================*/

/* 设备 ID / IMEI / IMSI / ICCID 字符串缓冲长度 */
#define MAX_ID_LEN 32  // 根据实际需要调整长度
/* 给模组下发的 AT 指令字符串缓冲长度 */
#define NET_CONFIG_CON_LEN 70
/*=========================================================================*/
/* 联网/上报过程中的错误类型（上报给服务器的错误码） */
typedef enum __attribute__ ((packed)){
    
    NET_ERR_F00         = 0,    // 00 	电池低电
    NET_ERR_F01         = 1,    // 01 	搜不到信号
    NET_ERR_F02         = 2,    // 02 	数据没应答
    NET_ERR_F03         = 3,    // 03 数据收发中断，没有收到结束帧
    NET_ERR_F04         = 4,    // 04 数据秘钥错误
    NET_ERR_F05         = 5,    // 05 没有电话卡
		NET_OK              = 0xFF,    // 正常
} NetStatus_TypeDef;

/*=========================================================================*/
//物联网用
/* 联网状态机的"AT 指令步骤"枚举：按顺序一步一步执行，
 * 枚举值会直接当数组下标用，顺序不能随意调整 */
typedef enum __attribute__ ((packed)){
    NET_STEP_AT=0,           	    ///< 1. ATI 确认模块型号（可选，用于识别）
		NET_CBC,										/* 查询电池电压（AT+CBC） */
		NET_CGATT,										//查询PS附着，1为已经附着
		NET_QIACT,										//查询场景激活
		NET_QGPSEND ,									//关闭GNSS
    NET_STEP_ECHO_OFF,          ///< 2. 关闭回显（ATE0）
		NET_STEP_QISEND_OFF,				///< 3关闭数据回显
		NET_STEP_CGSN,							///< 4查询IMEI识别码
    NET_STEP_SIM_STATUS,        ///< 4. 查询 SIM 卡状态（AT+CPIN?）
		NET_STEP_QCFG,							//自动搜网
		NET_STEP_CEREG_0,					///5.关闭自动上报
    NET_STEP_REG_STATUS,        ///< 5. 查询 4G 网络注册状态（AT+CREG? / AT+CEREG?）
		NET_STEP_RED_QLTS,												//网络校时
    NET_STEP_CMD_QENG,					///< 6. 查询当前注册详细情况	------------5
		NET_STEP_CIMI,							///< 7,查询IMSI
		NET_STEP_QCCID,						////<8,查询ICCID
    NET_STEP_TCP_CONTEXT_CFG,   ///< 8. 配置 TCP/IP PDP 上下文（AT+QICSGP=1,"CMNET"）
    NET_STEP_ACTIVATE_CONTEXT,  ///< 9. 激活 PDP 上下文（AT+QIACT=1）
		NET_STEP_AT_QIDEACT,					//去初始化
    NET_STEP_OPEN_SERVER,       ///< 10. 打开服务器连接（如 AT+QIOPEN=1,"TCP","ip",port）
		NET_STEP_READ,								//11网络检查
		NET_STEP_CMD_QISEND,				///< 12.发生数据-缓存模式下发生数据-定长-
		NET_STEP_CMD_QIRD,					///< 13.数据接收	-------------------------18
		NET_STEP_CMD_QICLOSE,				///< 14.关闭服务器	
		NET_STEP_CMD_QIDEACT,				//pdp去初始化	
		NET_STEP_DATA_MONITOR,		 //数据监视
		NET_STEP_QPOWD,					//关机
    NET_STEP_MAX                ///< 枚举总数（用于数组大小或边界检查）
} NetConfigStep_t;
/*=========================================================================*/
//状态机
/* 整机通讯状态机（比 AT 步骤更上层：从初始化到联网、收发、关机） */
typedef enum __attribute__ ((packed)){
    DEV_STATE_INIT = 0,          	// 初始化（设备上电/重启后初始状态）
		DEV_STATE_COMM,								//指令发送
    DEV_STATE_NET_CHECK,         // 网络检查（检测SIM卡/信号/网络可用性）
    DEV_STATE_SERVER_CONNECT,    // 服务器连接（发起TCP/UDP/HTTP/MQTT连接）
    DEV_STATE_CONN_CONFIRM,      // 连接确认（验证服务器响应/心跳/鉴权）
    DEV_STATE_DATA_SEND,         // 数据发送（上报采集数据/状态信息）
    DEV_STATE_DATA_RECV,         // 数据接收（接收服务器下行指令/配置参数）
		DEV_STATE_DATA_FX,					// 数据分拣
		DEV_STATE_DATA_JX,					//数据解析
    DEV_STATE_DATA_MONITOR,      // 数据监视（实时监控数据传输状态/异常）
    DEV_STATE_SHUTDOWN           // 关机（正常下电/异常重启前的收尾状态）
} CommState;
/*=========================================================================*/
/* 单帧接收缓冲最大长度（模组 QIRD 单次最多取这么多） */
#define GET_RX_DATA_LEN 255
/* **通讯收发大对象**（全局实例 upCom，.bss 段，约 1472 字节）
 * 上位机帧解析、命令分发、上层业务都围绕它工作。
 * 重要偏移（代码按字节偏移硬编码访问，改结构体必须同步改代码）：
 *   0x000 tx_buf[1000]  -> 组帧/回包都写这里
 *   0x3E8 rx_buf[255]   -> 上位机把原始帧拷进来
 *   0x4E8 tx_len        0x4EA rx_len        0x4F0 Head
 *   0x4F1 cmdCode       ★ 命令码（Up_Command 就是按这个字节查表分发的）
 *   0x4F4 mid（自增流水号，4 字节对齐）      0x4F8 comVer   0x4F9 cmd
 *   0x5BC nextData      0x5BD netDataEn     0x5BE claseEn */
typedef struct {

    uint8_t tx_buf[1000];          // 发送缓冲区（最大512字节，适配模组发送上限）  /* 组帧与回包缓冲 */
    uint8_t rx_buf[GET_RX_DATA_LEN];          // 接收缓冲区（最大255字节，适配模组接收上限）  /* 上位机原始帧拷入位置 */

    uint16_t tx_len;              // 待发送数据长度（实际要发送的字节数）
    uint16_t rx_len;              // 已接收数据长度（实际接收到的字节数）
		uint16_t rx_dataLen;	//数据长度-解析时使用
		uint16_t tx_dataLen;  //数据长度-发送数据用
		uint8_t Head;									//帧头
		uint8_t cmdCode;							//命令码
		uint32_t mid;			//自增码	   /* 帧流水号，帧内第 5~8 字节按大端反转后得到 */
		uint8_t comVer;		//版本号
		uint8_t cmd;//控制码      /* 控制码（区别于命令码，部分指令用它区分动作类型） */

		//物联网
		NetConfigStep_t netCon;		//AT指令  /* 当前执行到哪一步 AT 指令 */
		CommState comState;	//运行状态机  /* 当前处在通讯状态机的哪个状态 */
		uint8_t commCon[NET_CONFIG_CON_LEN];// 指令  /* 当前要发给模组的 AT 指令字符串 */
		bool net_err;//联网错误判断  /* 本次联网是否出错 */
		NetStatus_TypeDef netErr_type;//联网错误码  /* 出错时的具体错误码 */
		bool hostMode;								//是否是上位机模式  /* true=当前在跟掌机通信，false=跟服务器通信 */
    char imei[MAX_ID_LEN];      // "IMEI=xxxx;"   /* 模组 IMEI（设备唯一识别） */
    char imsi[MAX_ID_LEN];      // "IMSI=xxxx;"   /* SIM 卡 IMSI */
    char iccid[MAX_ID_LEN];     // "ICCID=xxxx;"	 /* SIM 卡 ICCID */
    int32_t   rssi;            // 信号强度（dBm，适用于无线通信）
		int32_t		snr;							// 信噪比
		uint8_t		reeiDJ;							// 信号等级  /* 换算成 0~3 档，给 LCD 信号格图标用 */
		uint8_t 	csq;								//CSQ值，BCD格式		
		
		uint8_t 	realTimeCount;			//主动上传实时条目，只上传1次
		uint8_t 	freezeCount;				//冻结数据条目
		uint8_t 	upNetEn;						//主动上传是否有后续帧
		uint8_t 	txCnt;							//数据发送计数器
//		uint8_t 	uploadEN;						//上位机数据使能 -----上位机数据、网络数据切换判断：1=上位机数据，2=网络数据，0=空闲
		
		uint32_t addr;								//冻结数据地址  /* 冻结数据读取游标 */
		uint8_t 	nextData;						//后续是否有数据 1有数据，0无数据

		bool 		netDataEn;						//网络数据判断，true=有数据，false=没有数据
		bool 		claseEn ;		//网络关闭标志  /* true=服务器连接已关闭 */
} UpCommObj;
/* 上面这个结构的全局实例（在库 comm_ht_server.o 里定义） */
extern UpCommObj upCom;
//upCom.rx_buf
/* ★**命令分发入口**：按 upCom.cmdCode 到库里的 CmdTable_up[]（40 项）查表，
 * 找到对应处理函数并调用。
 * 返回 处理函数的返回值（1=需要回包，0=不用回包）
 * 对应关系举例：命令码 0xC5 → Host_Exec_0x00C5() → 回调 cmd_Prod_paraEn()（进生产检测）*/
uint8_t Up_Command(UpCommObj *comm);

//生成检测回调
/* "生成检测"（生产检测）回调类型，无参无返回 */
typedef void (*drv_Exec_0x00C5_t)(void);
/* 注册上面这个回调（callbackInit() 里注册成 sys_run.c 的 cmd_Prod_paraEn）
 * 也就是说：上位机/掌机发命令码 0xC5 时，就会调用 cmd_Prod_paraEn() 进生产检测模式。 */
void drv_Exec_0x00C5_register_cb(drv_Exec_0x00C5_t cb);
/* 命令码 0x01 的处理函数：回一帧设备基础信息（型号/版本/表号等），
 * 返回 1 表示需要把 upCom.tx_buf 里的内容发回去 */
uint8_t Host_Exec_0x0001_Tx(UpCommObj *comm);
/* 命令码 0x11 的处理函数：读取冻结数据并组帧回包，返回 1 表示需要回包 */
uint8_t Host_Exec_0x0011(UpCommObj *comm); // 读取冻结数据
#endif
