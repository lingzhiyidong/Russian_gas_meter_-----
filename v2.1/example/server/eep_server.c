#include "eep_server.h"
#include "i2c_har.h"
#include "umu_data.h"
#include "err_server.h"
#include "lcd_server.h"
#include "valve_server.h"
#include "common_util.h"
#include "time_har.h"





//EC48
//历史数据存储==============================================================================================


//uint32_t addMax1 = ADDR_EVENT_MONTH_END;
//uint32_t addMax2 = MOD_PARAM_END;


//存储



//拆表检测使能=================================================================================

bool Eeprom_Tx_Dismount(void)
{
	if(!txBzw(MOD_DISMOUNT_TEST_STA_BZ)) return false;
	fst.dismount_test_sta = true;
	return true;
}

bool Eeprom_Rx_Dismount(void)
{
	if(rxBzw(MOD_DISMOUNT_TEST_STA_BZ))
	{
		fst.dismount_test_sta = true;
		return true;
	}
	return false;
}

//阀门状态存储=================================================================================
bool Eeprom_TX_Valve(void)
{

	if(!txBzw(MOD_VALVE_STATUS_BZ)) return false;
	valveSt.valveState.crc16 = Crc16Table(valveSt.data,VALVE_STATE_LEN-2);
	if(!EEPROM_Write(MOD_VALVE_STATUS,valveSt.data,VALVE_STATE_LEN)) return false;
	return true;
}
//阀门状态回调
static drv_valve_st_t valve_st=NULL;
void drv_valve_st_register_cb(drv_valve_st_t cb)
{
	valve_st = cb;
}

//读取

bool Eeprom_RX_Valve(void)
{
	if(!rxBzw(MOD_VALVE_STATUS_BZ))
	{
				valveSt.valveState.valcloTyp=0xFF;
				valveSt.valveState.valve_state=0x22;
				if(valve_st!=NULL) valve_st(0);
//				valveClose_Ctrl();//关阀
//				LCD_err_Info_Set(INFO_BIT_VALVE_KEY_OPEN);		
		return true;
	}
	uint8_t temp[VALVE_STATE_LEN]={0};
	if(EEPROM_Read(MOD_VALVE_STATUS,temp,VALVE_STATE_LEN))
	{
		uint16_t crc16 = Crc16Table(temp,VALVE_STATE_LEN-2);

		if(crc16==(temp[2]|temp[3]<<8))
		{
			for(uint8_t i=0;i<VALVE_STATE_LEN;i++)
			{
				valveSt.data[i] = temp[i];
			}
			
			if(valveSt.valveState.valve_state==0x11)
			{
				valveSt.valveState.valcloTyp=0xFF;
				valveSt.valveState.valve_state=0x22;
				if(valve_st!=NULL) valve_st(0);

				return true;
			}
			
			if(valveSt.valveState.valve_state!=0x11&&valveSt.valveState.valve_state!=0x22&&valveSt.valveState.valve_state!=0x33)
			{
				valveSt.valveState.valcloTyp=0xFF;
				valveSt.valveState.valve_state=0x22;
				if(valve_st!=NULL) valve_st(0);
				
				return true;
			}
			if(valveSt.valveState.valcloTyp<15)FaultActChk(valveSt.valveState.valcloTyp);
			return true;
		}
	}
				valveSt.valveState.valcloTyp=0xFF;
				valveSt.valveState.valve_state=0x22;
				if(valve_st!=NULL) valve_st(0);

	return false;
}	


//基表型号/生产配置=================================================================================
bool Eeprom_Tx_Devmodel(void)
{

	if(!txBzw(MOD_PARAM_DEVMODEL_BZ)) return false;
	uint8_t data[4];
	data[0] = g_dev_info.model;//基表型号
	data[1] = g_dev_info.baseMeterCfg;//生产配置
	uint16_t crc16 = Crc16Table(data,2);
	data[2] = crc16&0xFF;
	data[3] = (crc16>>8)&0xFF;
	if(!EEPROM_Write(MOD_PARAM_DEVMODEL,data,4)) return false;
	return true;
}

//读取
bool Eeprom_Rx_Devmodel(void)
{
	if(!rxBzw(MOD_PARAM_DEVMODEL_BZ)) return true;
	uint8_t data[4]={0};
	if(!EEPROM_Read(MOD_PARAM_DEVMODEL,data,4)) return false;
	uint16_t crc16 = Crc16Table(data,2);
	if(crc16==(data[2]|data[3]<<8))
	{
		g_dev_info.model = data[0];
		g_dev_info.baseMeterCfg = data[1];
	}
	return true;
}


//ip存储=================================================================================

bool Eeprom_Tx_IP(void)
{

	if(!txBzw(MOD_PARAM_IP_BZ)) return false;
	if(!EEPROM_Write(MOD_PARAM_IP,netServerCfg.data,NET_SERVER_CFG_LEN)) return false;
	return true;
}

//读取
bool Eeprom_Rx_IP(void)
{
	if(!rxBzw(MOD_PARAM_IP_BZ)) return true;
	uint8_t data[NET_SERVER_CFG_LEN];
	if(!EEPROM_Read(MOD_PARAM_IP,data,NET_SERVER_CFG_LEN)) return false;
	uint16_t crc16 = Crc16Table(data, NET_SERVER_CFG_LEN-2);
	
	if(crc16!=(data[NET_SERVER_CFG_LEN-2]|data[NET_SERVER_CFG_LEN-1]<<8)) return false;
	for(uint8_t i=0;i<NET_SERVER_CFG_LEN;i++)
	{
		netServerCfg.data[i]=data[i];
	}
	
	return true;
}

//id存储=================================================================================
bool Eeprom_Tx_ID(void)
{

	if(!txBzw(MOD_PARAM_ID_BZ)) return false;
	if(!EEPROM_Write(MOD_PARAM_ID,g_dev_info.serial_id,7)) return false;
	uint16_t crc16=Crc16Table(g_dev_info.serial_id,7);
	if(!EEPROM_Write(MOD_PARAM_ID+7,(uint8_t *)&crc16,2)) return false;
	return true;
}

//读取
bool Eeprom_Rx_ID(void)
{
	if(!rxBzw(MOD_PARAM_ID_BZ)) return true;
	uint8_t tempData[9];
	if(!EEPROM_Read(MOD_PARAM_ID,tempData,9)) return false;
	uint16_t crc16=Crc16Table(tempData,7);
	if(crc16!=(tempData[7]|tempData[8]<<8)) return false;
	for(uint8_t i=0;i<7;i++)
	{
		g_dev_info.serial_id[i] = tempData[i];
	}
	return true;
}

//时间存储=================================================================================
bool Eeprom_Tx_Time(void)
{

	if(!txBzw(MOD_PARAM_TIME_BZ)) return false;
	uint32_t time = Modbus_GetUnixTimestamp();
	if(!EEPROM_Write(MOD_PARAM_TIME,(uint8_t *)&time,4)) return false;
	return true;
}

//读取
bool Eeprom_Rx_Time(uint32_t *data)
{
    if(!rxBzw(MOD_PARAM_TIME_BZ)) return true;
    if(!EEPROM_Read(MOD_PARAM_TIME,(uint8_t *)data,4)) return false;
    return true;
}

/*压力补偿=====================================================================================================*/

bool Eeprom_Tx_PcompEn(void)
{

	if(!txBzw(MOD_PCOMP_EN_BZ)) return false;
	uint8_t data[3]={0};
	data[0] = g_dev_info.enPComp;
	uint16_t crc16 = Crc16Table(data, 1);
	data[1] = crc16&0xFF;
	data[2] = (crc16>>8)&0xFF;
	if(!EEPROM_Write(MOD_PCOMP_EN,data,3)) return false;
	return true;
}

//读取
bool Eeprom_Rx_PcompEn(void)
{
	g_dev_info.enPComp = 0;

	if(!rxBzw(MOD_PCOMP_EN_BZ)) return true;
	uint8_t data[3];
	if(!EEPROM_Read(MOD_PCOMP_EN,data,3)) return false;
	uint16_t crc16 = Crc16Table(data, 1);
	if(crc16!=(data[1]|data[2]<<8)) return false;
	g_dev_info.enPComp = data[0];
	return true;
}


/*失联天数=====================================================================================================*/
bool Eeprom_Tx_LostVal(void)
{

	if(!txBzw(MOD_LOST_VAL_BZ)) return false;
	if(!EEPROM_Write(MOD_LOST_VAL,lostVal.data,LOST_VALVE_T_LEN)) return false;
	return true;
}

//读取
bool Eeprom_Rx_LostVal(void)
{
	if(!rxBzw(MOD_LOST_VAL_BZ)) return true;
	uint8_t data[5];
	if(!EEPROM_Read(MOD_LOST_VAL,data,5)) return false;
	uint16_t crc16 = Crc16Table(data, LOST_VALVE_T_LEN-2);
	if(crc16!=(data[3]|data[4]<<8)) return false;
	for(uint8_t i=0;i<LOST_VALVE_T_LEN;i++)
	{
		lostVal.data[i]=data[i];
	}
	return true;
}

/*APN配置=====================================================================================================*/
bool Eeprom_Tx_APN(void)
{

	if(!txBzw(MOD_APN_CFG_BZ)) return false;
	if(!EEPROM_Write(MOD_APN_CFG,APN.data,APN_CFG_LEN)) return false;
	return true;
}

//读取
bool Eeprom_Rx_APN(void)
{
	if(!rxBzw(MOD_APN_CFG_BZ)) return true;
	uint8_t data[APN_CFG_LEN];
	if(!EEPROM_Read(MOD_APN_CFG,data,APN_CFG_LEN)) return false;
	uint16_t crc16 = Crc16Table(data, APN_CFG_LEN-2);
	
	if(crc16!=(data[APN_CFG_LEN-2]|data[APN_CFG_LEN-1]<<8)) return false;
	for(uint8_t i=0;i<APN_CFG_LEN;i++)
	{
		APN.data[i]=data[i];
	}
	return true;
}
/*小流量关阀配置=====================================================================================================*/
bool Eeprom_Tx_LowFlow(void)
{

	if(!txBzw(MOD_LOW_FLOW_CFG_BZ)) return false;
	if(!EEPROM_Write(MOD_LOW_FLOW_CFG,lowFlow.data,LOW_FLOW_CFG_LEN)) return false;
	return true;
}

//读取
bool Eeprom_Rx_LowFlow(void)
{
	if(!rxBzw(MOD_LOW_FLOW_CFG_BZ)) return true;
	uint8_t data[LOW_FLOW_CFG_LEN];
	if(!EEPROM_Read(MOD_LOW_FLOW_CFG,data,LOW_FLOW_CFG_LEN)) return false;
	uint16_t crc16 = Crc16Table(data, LOW_FLOW_CFG_LEN-2);
	
	if(crc16!=(data[LOW_FLOW_CFG_LEN-2]|data[LOW_FLOW_CFG_LEN-1]<<8)) return false;
	for(uint8_t i=0;i<LOW_FLOW_CFG_LEN;i++)
	{
		lowFlow.data[i]=data[i];
	}
	return true;
}
/*大流量关阀配置=====================================================================================================*/
bool Eeprom_Tx_HighFlow(void)
{

	if(!txBzw(MOD_HIGH_FLOW_CFG_BZ)) return false;
	if(!EEPROM_Write(MOD_HIGH_FLOW_CFG,highFlow.data,HIGH_FLOW_CFG_LEN)) return false;
	return true;
}

//读取
bool Eeprom_Rx_HighFlow(void)
{
	if(!rxBzw(MOD_HIGH_FLOW_CFG_BZ)) return true;
	uint8_t data[HIGH_FLOW_CFG_LEN];
	if(!EEPROM_Read(MOD_HIGH_FLOW_CFG,data,HIGH_FLOW_CFG_LEN)) return false;
	uint16_t crc16 = Crc16Table(data, HIGH_FLOW_CFG_LEN-2);
	
	if(crc16!=(data[HIGH_FLOW_CFG_LEN-2]|data[HIGH_FLOW_CFG_LEN-1]<<8)) return false;
	for(uint8_t i=0;i<HIGH_FLOW_CFG_LEN;i++)
	{
		highFlow.data[i]=data[i];
	}
	return true;
}

/*长时间不用气关阀配置=====================================================================================================*/
bool Eeprom_Tx_Nogas(void)
{

	if(!txBzw(MOD_NOGAS_CFG_BZ)) return false;
	if(!EEPROM_Write(MOD_NOGAS_CFG,noGasCfg.data,NO_GAS_CFG_LEN)) return false;
	return true;
}

//读取
bool Eeprom_Rx_Nogas(void)
{
	if(!rxBzw(MOD_NOGAS_CFG_BZ)) return true;
	uint8_t data[NO_GAS_CFG_LEN];
	if(!EEPROM_Read(MOD_NOGAS_CFG,data,NO_GAS_CFG_LEN)) return false;
	uint16_t crc16 = Crc16Table(data, NO_GAS_CFG_LEN-2);
	
	if(crc16!=(data[NO_GAS_CFG_LEN-2]|data[NO_GAS_CFG_LEN-1]<<8)) return false;
	for(uint8_t i=0;i<NO_GAS_CFG_LEN;i++)
	{
		noGasCfg.data[i]=data[i];
	}
	return true;
}


/*上传时间配置=====================================================================================================*/
bool Eeprom_Tx_Upload(void)
{

	if(!txBzw(MOD_UPLOAD_CFG_BZ)) return false;
	if(!EEPROM_Write(MOD_UPLOAD_CFG,upload.data,UPLOAD_CFG_LEN)) return false;
	return true;
}

//读取
bool Eeprom_Rx_Upload(void)
{
	if(!rxBzw(MOD_UPLOAD_CFG_BZ)) return true;
	uint8_t data[UPLOAD_CFG_LEN];
	if(!EEPROM_Read(MOD_UPLOAD_CFG,data,UPLOAD_CFG_LEN)) return false;
	uint16_t crc16 = Crc16Table(data, UPLOAD_CFG_LEN-2);
	
	if(crc16!=(data[UPLOAD_CFG_LEN-2]|data[UPLOAD_CFG_LEN-1]<<8)) return false;
	for(uint8_t i=0;i<UPLOAD_CFG_LEN;i++)
	{
		upload.data[i]=data[i];
	}
	return true;
}


/*冻结参数配置=====================================================================================================*/
bool Eeprom_Tx_Freeze(void)
{

	if(!txBzw(MOD_FREEZE_CFG_BZ)) return false;
	if(!EEPROM_Write(MOD_FREEZE_CFG,freeze.data,FREEZE_CFG_LEN)) return false;
	return true;
}

//读取
bool Eeprom_Rx_Freeze(void)
{
	if(!rxBzw(MOD_FREEZE_CFG_BZ)) return true;
	uint8_t data[FREEZE_CFG_LEN];
	if(!EEPROM_Read(MOD_FREEZE_CFG,data,FREEZE_CFG_LEN)) return false;
	uint16_t crc16 = Crc16Table(data, FREEZE_CFG_LEN-2);
	
	if(crc16!=(data[FREEZE_CFG_LEN-2]|data[FREEZE_CFG_LEN-1]<<8)) return false;
	for(uint8_t i=0;i<FREEZE_CFG_LEN;i++)
	{
		freeze.data[i]=data[i];
	}
	return true;
}


/*密钥参数配置=====================================================================================================*/
bool Eeprom_Tx_KeyCfg(void)
{

	if(!txBzw(MOD_KEYCFG_CFG_BZ)) return false;
	if(!EEPROM_Write(MOD_KEYCFG_CFG,keycfg.data,KEYCFG_CFG_LEN)) return false;
	return true;
}

//读取
bool Eeprom_Rx_KeyCfg(void)
{

	if(!rxBzw(MOD_KEYCFG_CFG_BZ)) return true;
	uint8_t data[KEYCFG_CFG_LEN];
	if(!EEPROM_Read(MOD_KEYCFG_CFG,data,KEYCFG_CFG_LEN)) return false;
	uint16_t crc16 = Crc16Table(data, KEYCFG_CFG_LEN-2);
	
	if(crc16!=(data[KEYCFG_CFG_LEN-2]|data[KEYCFG_CFG_LEN-1]<<8)) return false;
	for(uint8_t i=0;i<KEYCFG_CFG_LEN;i++)
	{
		keycfg.data[i]=data[i];
	}
	return true;
}

/*开阀漏气检测配置=====================================================================================================*/
bool Eeprom_Tx_Val_Leak(void)
{

	if(!txBzw(MOD_VALVE_LEAK_CFG_BZ)) return false;
	if(!EEPROM_Write(MOD_VALVE_LEAK_CFG,valLeakfg.data,VALVE_LEAK_CFG_LEN)) return false;
	return true;
}

//读取
bool Eeprom_Rx_Val_Leak(void)
{
	if(!rxBzw(MOD_VALVE_LEAK_CFG_BZ)) return true;
	if(!EEPROM_Read(MOD_VALVE_LEAK_CFG,valLeakfg.data,VALVE_LEAK_CFG_LEN)) return false;
	return true;
}


/*开盖检测配置=====================================================================================================*/
bool Eeprom_Tx_Cover(void)
{

	if(!txBzw(MOD_COVER_DETECT_BZ)) return false;
	covercfg.coverCfg.crc16 = Crc16Table(covercfg.data,COVER_DETECT_CFG_LEN-2);
	if(!EEPROM_Write(MOD_COVER_DETECT,covercfg.data,COVER_DETECT_CFG_LEN)) return false;
	return true;
}

//读取
bool Eeprom_Rx_Cover(void)
{
	if(!rxBzw(MOD_COVER_DETECT_BZ)) return true;
	uint8_t data[COVER_DETECT_CFG_LEN];
	if(!EEPROM_Read(MOD_COVER_DETECT,data,COVER_DETECT_CFG_LEN))return false;
	uint16_t crc16 = Crc16Table(data, COVER_DETECT_CFG_LEN-2);
	if(crc16!=(data[COVER_DETECT_CFG_LEN-2]|data[COVER_DETECT_CFG_LEN-1]<<8)) return false;
	for(uint8_t i=0;i<COVER_DETECT_CFG_LEN;i++)
	{
		covercfg.data[i]=data[i];
	}
	return true;
}


/*流量修正系数=====================================================================================================*/
bool Eeprom_Tx_FlowCorr(void)
{

	if(!txBzw(FLOW_CORR_ADDR_BZ)) return false;
	if(!EEPROM_Write(FLOW_CORR_ADDR,flowCf.data,FLOW_CORR_LEN)) return false;
	return true;
}

//读取
bool Eeprom_Rx_FlowCorr(void)
{
	if(!rxBzw(FLOW_CORR_ADDR_BZ)) return true;
	uint8_t data[FLOW_CORR_LEN];
	if(!EEPROM_Read(FLOW_CORR_ADDR,data,FLOW_CORR_LEN)) return false;
	uint16_t crc16 = Crc16Table(data, FLOW_CORR_LEN-2);
	
	if(crc16!=(data[FLOW_CORR_LEN-2]|data[FLOW_CORR_LEN-1]<<8)) return false;
	for(uint8_t i=0;i<FLOW_CORR_LEN;i++)
	{
		flowCf.data[i]=data[i];
	}
	return true;
}


//读取
bool Eeprom_Rx_Upload_Free(void)
{
	if(!rxBzw(MOD_UPLOAD_FREE_BZ)) return true;
	uint8_t data[NET_UPLOAD_FREE_LEN];
	if(!EEPROM_Read(MOD_UPLOAD_FREE,data,NET_UPLOAD_FREE_LEN)) return false;
	uint16_t crc16 = Crc16Table(data, NET_UPLOAD_FREE_LEN-2);
	
	if(crc16!=(data[NET_UPLOAD_FREE_LEN-2]|data[NET_UPLOAD_FREE_LEN-1]<<8)) return false;
	for(uint8_t i=0;i<NET_UPLOAD_FREE_LEN;i++)
	{
		upLoad_f.data[i]=data[i];
	}
	return true;
}


/*阀门控制数据存储=====================================================================================================*/
bool Eeprom_Tx_Valve_Ctrl(void)
{

	if(!txBzw(MOD_VALVE_CTRL_BZ)) return false;
	valveCtrl.valveCtrl.crc16 = Crc16Table(&valveCtrl.data[1], VALVE_CTRL_LEN-3);
	if(!EEPROM_Write(MOD_VALVE_CTRL,&valveCtrl.data[1],VALVE_CTRL_LEN-1)) return false;
	return true;
}

bool Eeprom_Rx_Valve_Ctrl(void)
{
	if(!rxBzw(MOD_VALVE_CTRL_BZ)) return true;
	uint8_t data[VALVE_CTRL_LEN-1];
	if(!EEPROM_Read(MOD_VALVE_CTRL,data,VALVE_CTRL_LEN-1)) return false;
	uint16_t crc16 = Crc16Table(data, VALVE_CTRL_LEN-3);
	if(crc16!=(data[VALVE_CTRL_LEN-3]|data[VALVE_CTRL_LEN-2]<<8)) return false;
	for(uint8_t i=0;i<VALVE_CTRL_LEN-1;i++)
	{
		valveCtrl.data[i+1]=data[i];
	}	
	return true;
}

/*========================================================================================================*/
//数据存储 /
bool Eeprom_Store(uint8_t cmd)
{
	if(cmd>=EEPROM_ITEM_MAX) return false;
    switch (cmd) {
			case EEPROM_ITEM_VALVE_STATE:        /* 阀门状态 */
				return Eeprom_TX_Valve();
			case EEPROM_ITEM_BASE_METER_CFG:     /* 基表配置 */
				return Eeprom_Tx_Devmodel();
			case EEPROM_ITEM_DEVICE_ID:          /* 表号(ID) */
				return Eeprom_Tx_ID();
			case EEPROM_ITEM_TIME:               /* 时间(RTC) */
				return Eeprom_Tx_Time();

			/* ---- 流量/累积量区 ---- */
			case EEPROM_ITEM_PRESS_COMPENSATE:   /* 压力补偿 */
				return Eeprom_Tx_PcompEn();
			case EEPROM_ITEM_FLOW_CORR:          /* 流量修正系数 */
				return Eeprom_Tx_FlowCorr();
			case EEPROM_ITEM_YEAR_ACCUMULATE:    /* 近一年累积量 */


			/* ---- 网络/通讯区 ---- */
			case EEPROM_ITEM_LOST_DAYS:          /* 失联天数 */
				return Eeprom_Tx_LostVal();
			case EEPROM_ITEM_APN_CFG:            /* APN配置 */
				return Eeprom_Tx_APN();
			case EEPROM_ITEM_IP:								 /* IP地址 */
				return Eeprom_Tx_IP();
			case EEPROM_ITEM_UPLOAD_TIME_CFG:    /* 上传时间配置 */
				return Eeprom_Tx_Upload();
			case EEPROM_ITEM_KEY_CFG:            /* 密钥参数配置 */
				return Eeprom_Tx_KeyCfg();
			case EEPROM_ITEM_UPLOAD:

			
			/* ---- 阀门控制区 ---- */
			case EEPROM_ITEM_LOW_FLOW_CLOSE:     /* 小流量关阀 */
				return Eeprom_Tx_LowFlow();
			case EEPROM_ITEM_HIGH_FLOW_CLOSE:    /* 大流量关阀 */
				return Eeprom_Tx_HighFlow();
			case EEPROM_ITEM_NOGAS_CLOSE:        /* 长时间不用气关阀 */
				return Eeprom_Tx_Nogas();
			case EEPROM_ITEM_VALVE_CTRL:         /* 阀门控制数据 */
				return Eeprom_Tx_Valve_Ctrl();

			/* ---- 冻结/历史区 ---- */
			case EEPROM_ITEM_FREEZE_CFG:         /* 冻结参数配置 */
				return Eeprom_Tx_Freeze();
			case EEPROM_ITEM_FREEZE_DATA:        /* 冻结数据存储 */

			case EEPROM_ITEM_HISTORY_HOUR:       /* 历史数据存储-小时 */

			case EEPROM_ITEM_HISTORY_DAY:        /* 历史数据存储-天 */


			/* ---- 安全检测区 ---- */
			case EEPROM_ITEM_LEAK_DETECT_CFG:    /* 开阀漏气检测配置 */
				return Eeprom_Tx_Val_Leak();
			case EEPROM_ITEM_COVER_DETECT_CFG:   /* 开盖检测配置 */
				return Eeprom_Tx_Cover();

			/* ---- 事件区 ---- */
			case EEPROM_ITEM_EVENT:              /* 事件存储 */
				return false;

    default:
        return false;
    }
}

