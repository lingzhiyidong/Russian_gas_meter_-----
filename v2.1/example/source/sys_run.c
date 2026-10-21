#include "sys_run.h"
#include "lpm.h"
#include "sq_board_har.h"
#include "umu_ap.h"
#include "key_har.h"
#include "time_har.h"
#include "lcd_server.h"
#include "cap_har.h"
#include "host_pc_ht_server.h"
#include "umu_data.h"
#include "comm_ht_server.h"
#include "valve_server.h"
#include "params_data.h"
#include "err_server.h"
#include "eep_server.h"
#include "common_util.h"
#include "net_har.h"
#include "host_pc_har.h"




static uint8_t tempMon=0;//月
static uint8_t lcdRefrDlyThr = 0;

void LcdRefrDlyChk(void) 
{
	lcdRefrDlyThr=1;
}
RunStatus rst={
	.enBit.sysComm=0,
	.netCommTxEn = false,
	.valve_status=0,
	.keyStaJudge=0,
	.hostStaJudge=0,
	.hostRunTime=0,
	.mode=MODE_WORK,
	.newDate={0},
	.usChanTime=0,
	.lcdRfTm=2,
	.Prod=0,
	.sys_run_s.sys_State=0
};


//日期确认函数
void cmd_SetDate(uint8_t year,uint8_t mon,uint8_t day)
{
	getTimeSec(&rrn_t.getMin,&rrn_t.runTime_min);
	rst.usChanTime = rrn_t.secCnt;
	rst.newDate[0] =year;
	rst.newDate[1] =mon;
	rst.newDate[2] =day;
	tempMon = mon;
	MonthHistory_Push(rst.newDate,fst.accuWrkCond);	
	freezeCfgInit();
	uploadCfgInit();
	
}

//rst.sys_run_s.run.run_1sKey
//=========================================================================================
static void cmd_runPara(RunStatus *rs_t);
static void cmd_flowSync(RunStatus *rs_t);
static void cmd_lcdPly(RunStatus *rs_t);
static void cmd_batVolt(RunStatus *rs_t);
static void cmd_netUp(RunStatus *rs_t);
static void cmd_hostStart(RunStatus *rs_t);
static void cmd_frozenSave(RunStatus *rs_t);
static void cmd_hourSave(RunStatus *rs_t);
static void cmd_daySave(RunStatus *rs_t);
static void cmd_monthSave(RunStatus *rs_t);
static void cmd_keyRun(RunStatus *rs_t);
static void cmd_errLog(RunStatus *rs_t);
static void cmd_valveCtrl(RunStatus *rs_t);
static void cmd_calibProc(RunStatus *rs_t);

//=========================================================================================

static bool prod_batEn =false;
static uint8_t facNum =0;
void cmd_Prod_paraEn(void)
{
	lcd_prod_test(Prod_INFO_23);
	rst.Prod =1;	
	prod_batEn = false;
	facNum =0;
	lcdRefrDlyThr=1;
	BatUnplugCheck_Init();	
}
static void cmd_runPara_EN(void)
{
	rst.enBit.sys_run.cmd_para=1;
}

void cmd_flowSync_EN(void)
{
		rst.enBit.sys_run.cmd_flow=1;
}

static uint8_t lcd_errPl=0;
void cmd_lcdPly_EN(void)
{
	if(lcdRefrDlyThr!=0)
	{
		lcdRefrDlyThr--;
		return;
	}
	
	rst.enBit.sys_run.cmd_lcd=1;
}

static void cmd_batVolt_EN(void)
{
	rst.enBit.sys_run.cmd_bat=1;
	
}



static void cmd_hostStart_EN(void)
{
	rst.enBit.sys_run.cmd_host=1;
	
}

void cmd_frozenSave_EN(void)
{
	rst.enBit.sys_run.cmd_frozen=1;
}

void cmd_hourSave_EN(void)
{
	rst.enBit.sys_run.cmd_hour=1;
	
}

void cmd_daySave_EN(void)
{
	rst.enBit.sys_run.cmd_day=1;
	
}

static void cmd_monthSave_EN(void)
{
	rst.enBit.sys_run.cmd_mon=1;
	
}


void cmd_keyRun_EN(void)
{
	lcd_errPl=0;
	rst.sys_run_s.run.run_key=1;//按键状态
	rst.enBit.sys_run.cmd_key=1;
}


void cmd_errLog_EN(void)
{
	rst.enBit.sys_run.cmd_err=1;

}


static void cmd_valveCtrl_EN(void)
{
	
	rst.enBit.sys_run.cmd_val=1;
}


static void cmd_calibProc_EN(void)
{
	rst.enBit.sys_run.cmd_calib=1;
}

//=========================================================================================

typedef struct {
    void (*handler)(RunStatus *rs_t);  
} CommandEntry;

static CommandEntry NMode[]=
{
	[0]={cmd_runPara},//0
	[1]={cmd_flowSync},//1
	[2]={cmd_lcdPly},//2
	[3]={cmd_batVolt},//3
	[4]={cmd_netUp},//4
	[5]={cmd_hostStart},//5
	[6]={cmd_frozenSave},//6	
	[7]={cmd_hourSave},//7
	[8]={cmd_daySave},//8
	[9]={cmd_monthSave},//9
	[10]={cmd_keyRun},//10
	[11]={cmd_errLog},//11
	[12]={cmd_valveCtrl},//12
	[13]={cmd_calibProc}//13
};

#define RUN_MAX_VAL   14
/*==============================================================================
 * 按键直接驱动阀门（调试/测试用，正式固件请把 VALVE_KEY_TEST_EN 置 0）
 *
 *   按住按键约 3 秒 -> 切换一次 开阀/关阀
 *
 *   为什么用轮询而不是原来的中断回调：
 *     PF7 下降沿中断只做三件事——清 rrn_t.key_time、置 key_flag、调用 s_key_cb()；
 *     而 s_key_cb 由 callbackInit() 注册，该函数在 HC32L17X.lib 里，本工程源码缺失，
 *     所以按键事件传不到应用层。getKeyFlag() 只依赖 key_flag 与 rrn_t.key_time，
 *     不依赖那个回调，因此可以安全地在主循环里轮询。
 *
 *   休眠时也能响应：LPTIM0 的 50ms 中断会把主循环唤醒，
 *   rrn_t.key_time 每 50ms +1，所以阈值单位是 50ms。
 *============================================================================*/
#define VALVE_KEY_TEST_EN      1      /* 1=启用按键开关阀测试  0=关闭（正式固件请置0） */
#define KEY_VALVE_TRIG_UNIT    3      /* 触发阈值：单位为【秒】（key_time 在 time_har.c 的 minJs>=20 分频后才自增，1 单位=1 秒），3 = 按住 3 秒 */

#if (VALVE_KEY_TEST_EN)
static void cmd_keyValveTest(void)
{
    static uint8_t keyDone = 0;       /* 本次按下是否已触发过，防重复 */
    uint8_t keyHold = 0;

    if (getKeyFlag(&keyHold) == 0)    /* 未按下 / 已松开 */
    {
        keyDone = 0;
        return;
    }

    if ((keyDone == 0) && (keyHold >= KEY_VALVE_TRIG_UNIT))
    {
        keyDone = 1;
        /* 当前是关阀(0x22)则开阀，否则关阀 */
        if (valveSt.valveState.valve_state == 0x22)
        {
            ValveCtrl(0);             /* 开阀 */
        }
        else
        {
            ValveCtrl(1);             /* 关阀 */
        }
        lcdPageSwitch(1);             /* 切回主显示页 */
    }
}
#endif
/*------------------------------------------------------------------------*/
void NormalMode(void)
{
	cmd_logicJudge(&rst); //逻辑判断
	for(uint8_t i=0;i<RUN_MAX_VAL;i++)
	{
        if(rst.enBit.sysComm & (1 << i)){
            NMode[i].handler(&rst);
        }		
	}
	checkStatus();
	if(rst.Prod==1) cmd_runPara_EN();
#if (VALVE_KEY_TEST_EN)
	cmd_keyValveTest();               /* 按键长按 3 秒切换开/关阀 */
#endif
	if(rst.enBit.sysComm==0)
	{
			Lpm_GotoDeepSleep(false);
	}
	
}

void set_sleep_comIdle(void)
{
	rst.enBit.sys_run.cmd_idle =1;
}
void zo_sleep_comIdle(void)
{
	rst.enBit.sys_run.cmd_idle =0;
}
/*------------------------------------------------------------------------*/
/*------------------------------------------------------------------------*/

// 生成测试
//关闭生产测试
void closeRunParn(void)
{
	rst.Prod =0;
}

static void cmd_runPara(RunStatus *rs_t)
{

	if(facNum==0&&lcdRefrDlyThr==0)
	{
		lcd_prod_test(Prod_INFO_22);
		LcdRefrDlyChk();
		facNum++;

	}else if(facNum==1&&lcdRefrDlyThr==0)
	{
				if(fst.ebat<320||fst.ebat>420)
				{
					lcd_prod_test(Prod_INFO_19);
				}else
				{
					lcd_disp.lcdPy = VOLTAGEMV;
					LCD_DisplayMeterPage(&lcd_disp);	
				}
				facNum++;	
				LcdRefrDlyChk();
	}else if(facNum==2&&lcdRefrDlyThr==0) 
	{
		if(fst.ibat<320||fst.ibat>420)
		{
			lcd_prod_test(Prod_INFO_20);
		}else
		{
			lcd_disp.lcdPy = VOLTAGEMV2;
			LCD_DisplayMeterPage(&lcd_disp);		
		}
		facNum++;	
		LcdRefrDlyChk();	
	}else if(facNum==3) 
	{
		valve_po_ctrl(1);
		facNum++;
	}else if(facNum==4) 
	{
		valve_po_ctrl(0);
		rs_t->valve_status=0;
		valveSt.valveState.valve_state=0x11;
		facNum++;
	}else if(facNum==5) 
	{
		bool tempBool = EEPROM_FactoryReset();
		
		if(tempBool)
		{
			lcd_prod_test(Prod_INFO_00);
		}else
		{
			lcd_prod_test(Prod_INFO_21);
		}
		facNum=0;
		LcdRefrDlyChk();
		closeRunParn();
	}

	rst.enBit.sys_run.cmd_para =0;
}

/*------------------------------------------------------------------------*/
// 流量数据获取
static void cmd_flowSync(RunStatus *rs_t)
{
	if(u_rxData_t.har==0x02)
	{
		getUmuData_ap(u_rxData_t.rxBuf,u_rxData_t.rxDataLen);
		rrn_t.pulseSw_time =0; //初始化
		if(rs_t->mode == MODE_CALIB && fst.pulse_on == 0) 
		{
			calibCommTx(0);
		}else if(rs_t->mode == MODE_WORK && fst.pulse_on == 1) //工作模式
		{
			calibCommTx(1); 
		}
		framBuf.isIdle= true;
		
	SplitResult_t tempSpl = split_u64(fst.stdQusm,4);
	static uint32_t tempFlow = 0;		
	if(tempSpl.high!=tempFlow)
	{
		noGasCfg.noGas.currentDays=0; 
		rrn_t.no_flow_hour=0;
		tempFlow = tempSpl.high;
	}		
		
	}else if(u_rxData_t.har==0x68) 
	{
		sendBaseData(u_rxData_t.rxBuf,u_rxData_t.rxDataLen);
	}else
	{
		rrn_t.pulseSw_time =0; //初始化
	}
	rst.usChanTime = rrn_t.secCnt;
	ChkFlowFault();
	rs_t->enBit.sys_run.cmd_flow =0;
}

/*------------------------------------------------------------------------*/
static uint8_t lcd_initPl =0;
static void cmd_lcdPly(RunStatus *rs_t)
{
	lcd_initPl++;
	if(lcd_errPl<254)lcd_errPl++;

		if(lcd_errPl>=3&&lcd_err_code_play())
		{
			lcd_code_play();
			if(lcd_errPl>=4)
			{
				lcd_errPl=0;
			}
			rs_t->enBit.sys_run.cmd_lcd=0;
			return;
		}
		
	if(lcd_initPl>=5)
	{
		lcd_disp.lcdPy=0;
	}
	
	LCD_DisplayMeterPage(&lcd_disp);
	rs_t->enBit.sys_run.cmd_lcd=0;
}
/*------------------------------------------------------------------------*/
static void cmd_batVolt(RunStatus *rs_t)
{
		rs_t->enBit.sys_run.cmd_bat=0;
}
/*------------------------------------------------------------------------*/
static void cmd_netUp(RunStatus *rs_t)
{
	if(Net_Run())
	{
		rst.netCommTxEn= false;
		rs_t->enBit.sys_run.cmd_net=0; //关闭--干完活再关
	}
	
}

/*------------------------------------------------------------------------*/
static void cmd_hostStart(RunStatus *rs_t)
{
	rs_t->hostRunTime = rrn_t.runTime_min;
	Host_ParseFrame();
	rs_t->enBit.sys_run.cmd_host=0;
}
/*------------------------------------------------------------------------*/
	static void cmd_frozenSave(RunStatus *rs_t)
	{
		Eeprom_Store(EEPROM_ITEM_FREEZE_DATA);
		rs_t->enBit.sys_run.cmd_frozen=0;		
	}

/*------------------------------------------------------------------------*/

static void cmd_hourSave(RunStatus *rs_t)
{
	Eeprom_Store(EEPROM_ITEM_HISTORY_HOUR);
	rs_t->enBit.sys_run.cmd_hour=0;
}
/*------------------------------------------------------------------------*/

static void cmd_daySave(RunStatus *rs_t)
{
	uint8_t tempDate[3]={0};
	getTimeDate(tempDate);
	rs_t->newDate[0] =tempDate[0];
	rs_t->newDate[1] =tempDate[1];
	rs_t->newDate[2] =tempDate[2];
	getTimeSec(&rrn_t.getMin,&rrn_t.runTime_min);
	rst.usChanTime = rrn_t.secCnt;

	if(freeze.freezeCfg.freezeType==1||freeze.freezeCfg.freezeType==2)
	{
		freeze.freezeCfg.freezeMin = BcdToHex_Byte(freeze.freezeCfg.startTime[1])*60+BcdToHex_Byte(freeze.freezeCfg.startTime[2]);
		if(freeze.freezeCfg.freezeMin>=1440) freeze.freezeCfg.freezeMin =rrn_t.runTime_min; 
	}else if(freeze.freezeCfg.freezeType==3)
	{
		freeze.freezeCfg.freezeMin =BcdToHex_Byte(freeze.freezeCfg.startTime[2]); //分钟在此更新
		if(freeze.freezeCfg.freezeMin<rrn_t.runTime_min) freeze.freezeCfg.freezeMin =rrn_t.runTime_min;

	}else
	{
		freeze.freezeCfg.freezeMin = rrn_t.runTime_min;
	}
	

	if(upload.uploadCfg.uploadMode==1||upload.uploadCfg.uploadMode==2)
	{
		upload.uploadCfg.uploadMin = BcdToHex_Byte(upload.uploadCfg.uploadTime[1])*60+BcdToHex_Byte(upload.uploadCfg.uploadTime[2]);
		if(upload.uploadCfg.uploadMin>=1440) upload.uploadCfg.uploadMin =rrn_t.runTime_min; 
		
	}else if(upload.uploadCfg.uploadMode==3)
	{
		upload.uploadCfg.uploadMin =BcdToHex_Byte(upload.uploadCfg.uploadTime[2]);
		if(upload.uploadCfg.uploadMin>=1440) upload.uploadCfg.uploadMin =rrn_t.runTime_min; 
		if(upload.uploadCfg.uploadMin<rrn_t.runTime_min)upload.uploadCfg.uploadMin=rrn_t.runTime_min;		
	}else
	{
		upload.uploadCfg.uploadMin =rrn_t.runTime_min; 
	}
	
	if(rs_t->newDate[1]!=tempMon)
	{

		cmd_monthSave_EN();
		tempMon = rs_t->newDate[1];
	}


	Eeprom_Store(EEPROM_ITEM_YEAR_ACCUMULATE);

	MonthHistory_Push(rs_t->newDate,fst.accuWrkCond);
	
	rs_t->enBit.sys_run.cmd_day=0;
}

/*------------------------------------------------------------------------*/
// 月唤醒
static void cmd_monthSave(RunStatus *rs_t)
{
	upload.uploadCfg.newDay = BcdToHex_Byte(upload.uploadCfg.uploadTime[0]);
	freeze.freezeCfg.newDay = BcdToHex_Byte(freeze.freezeCfg.startTime[0]);
	rs_t->enBit.sys_run.cmd_mon=0;
}

/*------------------------------------------------------------------------*/

void cmd_keyRun(RunStatus *rs_t)
{
		lcd_initPl=0;
		lcdPageSwitch(1);
		Host_Ht_Start();	
		rs_t->hostRunTime = rrn_t.runTime_min;
		rs_t->hostStaJudge =1; 
		rs_t->enBit.sys_run.cmd_key=0;
	
		if(valveSt.valveState.valve_state==0x22) //开阀
		{

			if(Meter_Confirm())
			{
				if(fst.ebat>280||fst.ibat>280)
				{
					valveSt.valveState.valve_state=0x11;		
				}
					
			}
		}	
		LCD_err_Info_Clr(INFO_BIT_VALVE_KEY_OPEN); //消除按键开阀	
	
}

/*------------------------------------------------------------------------*/
// 冻结数据读取日志处理
static void cmd_errLog(RunStatus *rs_t)
{
	static uint8_t logJs =0;
	if(getUs(500000))
	{
		if(Read_FreezeData())
		{
			rs_t ->hostRunTime =rrn_t.runTime_min; 
			logJs++;
			if(logJs>=25)
			{
				logJs=0;
				rs_t->enBit.sys_run.cmd_err=0;				
			}
		}else
		{
			rs_t->enBit.sys_run.cmd_err=0;
			logJs=0;
		}			
	}
}

/*------------------------------------------------------------------------*/
// 阀门控制
static void cmd_valveCtrl(RunStatus *rs_t)
{

	rst.enBit.sys_run.cmd_val=0;
}

/*------------------------------------------------------------------------*/
void calibCommTx(uint8_t comm)
{
		if(comm==0)
		{
			framBuf.txData[0] = 0xFC;
			framBuf.txData[1] = 0x20;
			framBuf.txLen=2;
			framBuf.framEn = true;
		}else
		{
			framBuf.txData[0] = 0xFC;
			framBuf.txData[1] = 0x00;
			framBuf.txLen=2;
			framBuf.framEn = true;			
		}
}
// 计量标定
static void cmd_calibProc(RunStatus *rs_t)
{
	rs_t->enBit.sys_run.cmd_calib=0;
}

//=========================================================================================

void lcdPageSwitch(uint8_t pageId)
{
	Lcd_play_t(pageId); //页面切换
	cmd_lcdPly_EN();
}






