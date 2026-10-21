#ifndef __SYS_RUN_H__
#define __SYS_RUN_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：sys_run.h
 * 作用：**主循环调度核心** —— 命令使能位、运行状态、整机运行状态结构 rst，
 *       以及所有 cmd_xxx 处理函数的声明。
 * 调度模型（见 sys_run.c 的 NormalMode()）：
 *   主循环每转一圈：
 *     1) cmd_logicJudge(&rst)    —— 各种事件投递/计时/上位机通讯（实现在库里）
 *     2) for(i=0;i<14;i++) if(rst.enBit.sysComm & (1<<i)) NMode[i].handler(&rst)
 *        —— 按 16 位命令位逐位触发对应处理函数（NMode[] 是 14 项的函数表）
 *     3) checkStatus()           —— 状态复核
 *     4) if(rst.Prod==1) cmd_runPara_EN()   —— 生产检测流程推进
 *     5) if(rst.enBit.sysComm==0) Lpm_GotoDeepSleep(false)  —— 没活干就睡
 * 注意：rst 是 .data 段变量（RAM 0x200000A8，共 28 字节），
 *       库里的 cmd_logicJudge 也直接按字节偏移访问它，改结构体会连带影响库！
 * =========================================================================*/


/* 工作模式 */
typedef enum
{
    MODE_WORK, //工作模式（正常计量）
    MODE_CALIB //标定模式（计量标定/脉冲输出）
} Mode_t;


/* 命令使能位集合（16 位，每一位对应一个 cmd_xxx 处理函数）
 * 按位触发：哪一位置 1，主循环就调用一次对应的 handler；
 * handler 执行完自己把对应位清 0（干完即清，避免重复执行）。 */
typedef union
{
	uint16_t sysComm;                  /* 整体 16 位：0 = 没有任何活要干，主循环会去睡觉 */
	struct {
		uint16_t cmd_para		:1;				//生成测试 调用 			cmd_runPara; 1   /* 生产检测流程推进 */
		uint16_t cmd_flow 	:1;				//流量数据获取 调用 	cmm_flowSync 2   /* 解析基表帧、拿流量/温度/压力 */
		uint16_t cmd_lcd		:1;				//LCD刷新	调用 			cmd_lcdPly 3      /* 刷一屏 LCD */
		uint16_t cmd_bat		:1;				//电池电量采集 			cmd_batVolt 4     /* 电池电压采样（当前是空桩，没实现） */
		uint16_t cmd_net		:1;				//网络信息上传 			cmd_netUp; 5      /* 跑一轮联网状态机/上传 */
		uint16_t cmd_host		:1;				//上位机运行 				cmd_hostStart 6   /* 上位机/红外通讯处理 */
		uint16_t cmd_frozen	:1;				//冻结数据						cmd_frozenSave 7  /* 冻结数据归档 */
		uint16_t cmd_hour		:1;				//时历史记录归档			cmd_hourSave; 8   /* 时历史记录存 EEPROM */
		uint16_t cmd_day		:1;				//日历史记录归档 		cmd_daySave; 9    /* 日历史记录存 EEPROM */
		uint16_t cmd_mon		:1;				//月历史记录归档 	 	cmd_monthSave; 10 /* 月历史记录存 EEPROM */
		uint16_t cmd_key		:1;				//按钮逻辑判断				cmd_keyRun; 11    /* 按键动作（翻页/开阀判断） */
		uint16_t cmd_err  	:1;				//错误日志处理				cmd_errLog; 12    /* 故障日志读取/上报 */
		uint16_t cmd_val		:1;				//阀门控制						cmd_valveCtrl; 13 /* 阀门控制（当前是空桩） */
		uint16_t cmd_calib 	:1;				//计量标定						cmd_calibProc; 14 /* 计量标定处理（当前是空桩） */
		uint16_t cmd_idle		:2;				//空闲-临时变量用，最大值不得超过15  /* 备用位，当前只用来让 sysComm 非 0（阻止睡眠） */
	}sys_run;
}SystemCommand;

//运行状态结构体
/* 按键/运行状态位集合 */
typedef union
{
		uint16_t sys_State;            /* 整体 16 位 */
	struct {
		uint16_t run_key :1;			//按键状态 0=松开 1=按下
		uint16_t run_1sKey:1;			//1秒短按键 0=无 1=有
		uint16_t run_3sKey:1;			//3秒长按键 0=无 1=有
		uint16_t run_5sKey:1;			//5秒长按键 0=无 1=有
		uint16_t run_8sKey:1;			//8秒长按键 0=无 1=有
		
	}run;
}System_RunState;

/* 整机运行状态（全局实例 rst，RAM 0x200000A8，共 28 字节，.data 段）
 * 各字段偏移（库里的 cmd_logicJudge 按这些偏移直接访问，不能随意改动顺序）：
 *   0x00 enBit  0x02 sys_run_s  0x04 netCommTxEn  0x05 valve_status
 *   0x06 keyStaJudge  0x07 hostStaJudge  0x08 hostRunTime  0x0A mode
 *   0x0B newDate[3]  0x10 usChanTime  0x14 lcdRfTm  0x15 Prod  0x18 umu_tx_time */
typedef struct {
    SystemCommand enBit;		//函数使能位（上面那个 16 位命令位集合）
		System_RunState sys_run_s;//运行状态（按键长短按状态位）
	
		bool netCommTxEn; //上传类型空闲判断 ---不可重复使能上传  /* 正在上传时置 1，防止重入/重复上传 */
		uint8_t valve_status;//阀门实时状态，0 开阀，1关阀。
		uint8_t keyStaJudge;	//按键逻辑判断开关 0关，1开  /* 1=允许按键逻辑（按键中断后置 1） */
		uint8_t hostStaJudge;	//上位机开关判断 0关，1开  /* 1=上位机通讯窗口已打开（2 分钟超时自动关） */
		uint16_t hostRunTime;//上位机运行时间，单位：分  /* 打开窗口时的分钟时间戳，用来算超时 */
		Mode_t mode;				//工作模式-标定模式
		uint8_t newDate[3];	 //当前日期，用于存储和上传，存储年/月/日 16进制格式
		uint32_t usChanTime;	//超声流道故障判断，超过2分钟无数据即为故障.  /* 上一次收到基表帧的秒时间戳 */
		uint8_t lcdRfTm;		 //LCD刷新时间  /* 翻页/刷新的间隔秒数，初值 2 */
		uint8_t Prod;				//生产测试/1=开，0=关  /* 生产检测模式标志，1=正在跑 cmd_runPara 流程 */
	
		uint32_t umu_tx_time;//数据发送时间间隔  /* 向基表发问询帧的间隔 */
} RunStatus;

/* 上面这个结构的全局实例（在 sys_run.c 里定义，.data 段） */
extern RunStatus rst;

/* 把基表数据打包成帧发出去（内部用 framBuf 发送缓存） */
void sp_board_txData(void);
/* 注册所有"底层→业务"的回调（按键、开盖、基表收帧、网络收帧、出错上报、
 * LCD 刷新、冻结数据读取、阀门状态变化……），上电时调用一次 */
void callbackInit(void);
/* 主循环主体（由 main 的 while(1) 反复调用），调度逻辑见文件头注释 */
void NormalMode(void);
/* 标定向基表发指令
 * comm : 0 = 退出标定（发 0xFC 0x20），1 = 进入标定（发 0xFC 0x00） */
void calibCommTx(uint8_t comm);
/* LCD 翻页
 * pageId : 1 = 下一页（lcdPy++，到最后回绕到 0），其它值 = 回到第 0 页 */
void lcdPageSwitch(uint8_t pageId);
/* 播放 LCD 错误/提示码（按 lcd_disp.info_bits 里的内容显示对应提示） */
void lcd_code_play(void);
/* 流量异常处理（反向/超量程等，内部调用 setState 置故障位） */
void flowErr(void);
/* 流量故障检测（大流量/小流量按分钟计数，超时关阀） */
void ChkFlowFault(void);
/* 设置 LCD 刷新延时门槛：置 1 后要经过一个 LCD 刷新周期才会再刷（防止刷太快） */
void LcdRefrDlyChk(void) ;
/* 置"需要跑一轮联网上传"命令位（cmd_net = 1） */
void cmd_netUp_EN(void);
/* 冻结参数初始化（按当前时间算出下一次冻结时刻） */
void freezeCfgInit(void);
/* 上传参数初始化（按当前时间算出下一次上传时刻） */
void uploadCfgInit(void);
/* 逻辑判断总入口（实现在库 sys_run_bin.o）：事件投递、计时、上位机通讯窗口、
 * LCD 刷新节奏、阀门关闭计数等都在这里。主循环第一件事就是调它。 */
void cmd_logicJudge(RunStatus *rs_t);
/* 请求刷新一次 LCD：若刷新延时门槛没到就先递减并返回，到时才置 cmd_lcd 位 */
void cmd_lcdPly_EN(void);
/* 置"时历史记录归档"命令位（cmd_hour = 1） */
void cmd_hourSave_EN(void);
/* 置"冻结数据归档"命令位（cmd_frozen = 1） */
void cmd_frozenSave_EN(void);
/* 置"基表流量数据获取"命令位（cmd_flow = 1），由基表收帧回调触发 */
void cmd_flowSync_EN(void);
/* 置"按键动作"命令位（cmd_key = 1）并清错误提示计数，按键中断里调用 */
void cmd_keyRun_EN(void);
/* **进入生产检测模式**的唯一入口：
 *   显示 "--------" → rst.Prod=1 → facNum=0 → 置 LCD 刷新门槛 → 启动电池 ADC 采样
 * 它被注册成上位机命令码 0xC5 的回调（drv_Exec_0x00C5_register_cb），
 * 也就是说必须由掌机/上位机发 0xC5 命令帧才能触发。 */
void cmd_Prod_paraEn(void);
/* 日期确认：记录新日期、越月时把上个月用量压入月历史、并重置冻结/上传时刻
 * year/mon/day : 年月日（十六进制数值形式） */
void cmd_SetDate(uint8_t year,uint8_t mon,uint8_t day);
/* 置"日历史记录归档"命令位（cmd_day = 1） */
void cmd_daySave_EN(void);
/* 置"错误日志处理"命令位（cmd_err = 1） */
void cmd_errLog_EN(void);
/* 冻结参数初始化（重复声明，与第 80 行等价，历史遗留） */
void freezeCfgInit(void);
/* 上传参数初始化（重复声明，与第 81 行等价，历史遗留） */
void uploadCfgInit(void);
#endif
