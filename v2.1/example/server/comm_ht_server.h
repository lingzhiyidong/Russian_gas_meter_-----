#ifndef __COMM_HT_SERVER_H__
#define __COMM_HT_SERVER_H__
#include "stdbool.h"
#include "ddl.h"

#define MAX_ID_LEN 32  // 根据实际需要调整长度
#define NET_CONFIG_CON_LEN 70
/*=========================================================================*/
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
typedef enum __attribute__ ((packed)){
    NET_STEP_AT=0,           	    ///< 1. ATI 确认模块型号（可选，用于识别）
		NET_CBC,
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
#define GET_RX_DATA_LEN 255
typedef struct {

    uint8_t tx_buf[1000];          // 发送缓冲区（最大512字节，适配模组发送上限）
    uint8_t rx_buf[GET_RX_DATA_LEN];          // 接收缓冲区（最大255字节，适配模组接收上限）

    uint16_t tx_len;              // 待发送数据长度（实际要发送的字节数）
    uint16_t rx_len;              // 已接收数据长度（实际接收到的字节数）
		uint16_t rx_dataLen;	//数据长度-解析时使用
		uint16_t tx_dataLen;  //数据长度-发送数据用
		uint8_t Head;									//帧头
		uint8_t cmdCode;							//命令码
		uint32_t mid;			//自增码	
		uint8_t comVer;		//版本号
		uint8_t cmd;//控制码

		//物联网
		NetConfigStep_t netCon;		//AT指令
		CommState comState;	//运行状态机
		uint8_t commCon[NET_CONFIG_CON_LEN];// 指令
		bool net_err;//联网错误判断
		NetStatus_TypeDef netErr_type;//联网错误码
		bool hostMode;								//是否是上位机模式
    char imei[MAX_ID_LEN];      // "IMEI=xxxx;"
    char imsi[MAX_ID_LEN];      // "IMSI=xxxx;"
    char iccid[MAX_ID_LEN];     // "ICCID=xxxx;"	
    int32_t   rssi;            // 信号强度（dBm，适用于无线通信）
		int32_t		snr;							// 信噪比
		uint8_t		reeiDJ;							// 信号等级
		uint8_t 	csq;								//CSQ值，BCD格式		
		
		uint8_t 	realTimeCount;			//主动上传实时条目，只上传1次
		uint8_t 	freezeCount;				//冻结数据条目
		uint8_t 	upNetEn;						//主动上传是否有后续帧
		uint8_t 	txCnt;							//数据发送计数器
//		uint8_t 	uploadEN;						//上位机数据使能 -----上位机数据、网络数据切换判断：1=上位机数据，2=网络数据，0=空闲
		
		uint32_t addr;								//冻结数据地址
		uint8_t  nextData;						//后续是否有数据 1有数据，0无数据

		bool 		netDataEn;						//网络数据判断，true=有数据，false=没有数据
		bool 		claseEn ;		//网络关闭标志
} UpCommObj;
extern UpCommObj upCom;
//upCom.rx_buf
uint8_t Up_Command(UpCommObj *comm);

//生成检测回调
typedef void (*drv_Exec_0x00C5_t)(void);
void drv_Exec_0x00C5_register_cb(drv_Exec_0x00C5_t cb);
uint8_t Host_Exec_0x0001_Tx(UpCommObj *comm);
uint8_t Host_Exec_0x0011(UpCommObj *comm); // 读取冻结数据
#endif