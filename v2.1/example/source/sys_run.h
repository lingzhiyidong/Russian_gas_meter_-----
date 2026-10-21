#ifndef __SYS_RUN_H__
#define __SYS_RUN_H__
#include "stdbool.h"
#include "ddl.h"


typedef enum
{
    MODE_WORK, //工作模式
    MODE_CALIB //标定模式
} Mode_t;


	
typedef union
{
	uint16_t sysComm;
	struct {
		uint16_t cmd_para		:1;				//生成测试 调用 			cmd_runPara; 1
		uint16_t cmd_flow 	:1;				//流量数据获取 调用 	cmm_flowSync 2
		uint16_t cmd_lcd		:1;				//LCD刷新	调用 			cmd_lcdPly 3
		uint16_t cmd_bat		:1;				//电池电量采集 			cmd_batVolt 4
		uint16_t cmd_net		:1;				//网络信息上传 			cmd_netUp; 5
		uint16_t cmd_host		:1;				//上位机运行 				cmd_hostStart 6
		uint16_t cmd_frozen	:1;				//冻结数据						cmd_frozenSave 7
		uint16_t cmd_hour		:1;				//时历史记录归档			cmd_hourSave; 8
		uint16_t cmd_day		:1;				//日历史记录归档 		cmd_daySave; 9
		uint16_t cmd_mon		:1;				//月历史记录归档 	 	cmd_monthSave; 10
		uint16_t cmd_key		:1;				//按钮逻辑判断				cmd_keyRun; 11
		uint16_t cmd_err  	:1;				//错误日志处理				cmd_errLog; 12
		uint16_t cmd_val		:1;				//阀门控制						cmd_valveCtrl; 13
		uint16_t cmd_calib 	:1;				//计量标定						cmd_calibProc; 14
		uint16_t cmd_idle		:2;				//空闲-临时变量用，最大值不得超过15
	}sys_run;
}SystemCommand;

//运行状态结构体
typedef union
{
		uint16_t sys_State;
	struct {
		uint16_t run_key :1;			//按键状态 0=松开 1=按下
		uint16_t run_1sKey:1;			//1秒短按键 0=无 1=有
		uint16_t run_3sKey:1;			//3秒长按键 0=无 1=有
		uint16_t run_5sKey:1;			//5秒长按键 0=无 1=有
		uint16_t run_8sKey:1;			//8秒长按键 0=无 1=有
		
	}run;
}System_RunState;
typedef struct {
    SystemCommand enBit;		//函数使能位
		System_RunState sys_run_s;//运行状态
	
		bool netCommTxEn; //上传类型空闲判断 ---不可重复使能上传
		uint8_t valve_status;//阀门实时状态，0 开阀，1关阀。
		uint8_t keyStaJudge;	//按键逻辑判断开关 0关，1开
		uint8_t hostStaJudge;	//上位机开关判断 0关，1开
		uint16_t hostRunTime;//上位机运行时间，单位：分
		Mode_t mode;				//工作模式-标定模式
		uint8_t newDate[3];	 //当前日期，用于存储和上传，存储年/月/日 16进制格式
		uint32_t usChanTime;	//超声流道故障判断，超过2分钟无数据即为故障.
		uint8_t lcdRfTm;		 //LCD刷新时间
		uint8_t Prod;				//生产测试/1=开，0=关
	
		uint32_t umu_tx_time;//数据发送时间间隔
} RunStatus;

extern RunStatus rst;

void sp_board_txData(void);
void callbackInit(void);
void NormalMode(void);
void calibCommTx(uint8_t comm);
void lcdPageSwitch(uint8_t pageId);
void lcd_code_play(void);
void flowErr(void);
void ChkFlowFault(void);
void LcdRefrDlyChk(void) ;
void cmd_netUp_EN(void);
void freezeCfgInit(void);
void uploadCfgInit(void);
void cmd_logicJudge(RunStatus *rs_t);
void cmd_lcdPly_EN(void);
void cmd_hourSave_EN(void);
void cmd_frozenSave_EN(void);
void cmd_flowSync_EN(void);
void cmd_keyRun_EN(void);
void cmd_Prod_paraEn(void);
void cmd_SetDate(uint8_t year,uint8_t mon,uint8_t day);
void cmd_daySave_EN(void);
void cmd_errLog_EN(void);
void freezeCfgInit(void);
void uploadCfgInit(void);
#endif