#include "valve_server.h"
#include "valve_har.h"
#include "lcd_server.h"
#include "eep_server.h"
#include "err_server.h"
#include "umu_data.h"
#include "time_har.h"

static drv_valve_netUp_t valve_netUp = NULL;
void drv_valve_netUp_register_cb(drv_valve_netUp_t cb)
{
	valve_netUp = cb;
}
	
void valveOpen_Ctrl(void)
{
	Valve_Open();
	lcd_disp.disp_flag.valve =0;
	clearState(ZT1_VALVE_CLOSED);//阀门开
	clearState(ZT1_METER_REMOVED);//拆表
				clearState(ZT1_LONG_NO_GAS);//长期不用气
				clearState(ZT1_BIG_FLOW);//大流量
				clearState(ZT1_REMOTE_CLOSE);//远程关阀
				clearState(ZT1_REVERSE_FLOW);//反向流量
				clearState(ZT1_SMALL_FLOW);//小流量故障
				clearState(ZT1_LONG_NO_UPLOAD);//长期失联
				clearState(ZT1_VALVE_FAULT);//阀门直通	
				clearState(ZT1_LOW_BAT_2);//二级掉电
	
	
	lcd_disp.info_bits=0;
	Eeprom_Store(EEPROM_ITEM_VALVE_STATE); //存储阀门状态
}

void valveClose_Ctrl(void)
{
	Valve_Close();
	lcd_disp.disp_flag.valve =1;
	setState(ZT1_VALVE_CLOSED); //阀门关
	Eeprom_Store(EEPROM_ITEM_VALVE_STATE); //存储阀门状态
	clearState(ZT1_FORCE_OPEN);//关闭强制开阀状态
}
//阀门控制
uint8_t  ValveCtrl(uint8_t val)
{
				if(val==0) //开阀
				{

						valveOpen_Ctrl();
						//存储阀门状态

						//g_run_param.eter_sta =0; //阀门打开后所有故障清零--指令不对，不能全部归零
						clearState(ZT1_LEAK_ALARM);//泄露报警
						clearState(ZT1_REMOTE_CLOSE);//远程关阀
					
						LCD_err_Info_Clr(INFO_BIT_VALVE_WIRELESS);
						LCD_err_Info_Clr(INFO_BIT_VALVE_NORMAL);
						LCD_err_Info_Clr(INFO_BIT_VALVE_KEY_OPEN); //消除按键开阀
						setDetectTime(rrn_t.runTime_min); //开阀简陋时间初始化
						
						if(valve_netUp!=NULL)
						{
							valve_netUp();
						}
				}else//关阀
				{
					valveClose_Ctrl();
						if(valve_netUp!=NULL&&valveSt.valveState.valcloTyp!=5)
						{
							valve_netUp();
						}					
					return 1;//返回关阀状态
				}
			return 0;
}

//生产检测
uint8_t valve_po_ctrl(uint8_t val)
{
	if(val==0) //开阀
	{
		valveOpen_Ctrl();
		LCD_err_Info_Clr(INFO_BIT_VALVE_WIRELESS);
		LCD_err_Info_Clr(INFO_BIT_VALVE_NORMAL);	
		LCD_err_Info_Clr(INFO_BIT_VALVE_KEY_OPEN); //消除按键开阀	

	}else
	{
		valveClose_Ctrl();
		return 1;
	}
	return 0;
}