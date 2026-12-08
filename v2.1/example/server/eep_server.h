#ifndef __EEP_SERVER_H__
#define __EEP_SERVER_H__
#include "stdbool.h"
#include "ddl.h"
#include "params_data.h"
#define EVENTERR_LEN 7

#define IDX_FLAG 0xABAC

#define IDX_START_ADDR 0x0000U //开始地址


#define MOD_DISMOUNT_TEST_STA_BZ	(IDX_START_ADDR)    
#define MOD_PARAM_DEVMODEL_BZ 		(MOD_DISMOUNT_TEST_STA_BZ+2) 
#define MOD_PARAM_ID_BZ 					(MOD_PARAM_DEVMODEL_BZ+2) 
#define TM_CL_EN_BZ 							(MOD_PARAM_ID_BZ+2)
#define MOD_VALVE_STATUS_BZ				(TM_CL_EN_BZ+2)  
#define MOD_PARAM_IP_BZ 					(MOD_VALVE_STATUS_BZ+2) 
#define MOD_PCOMP_EN_BZ 					(MOD_PARAM_IP_BZ+2) 
#define MOD_LOST_VAL_BZ 					(MOD_PCOMP_EN_BZ+2) 
#define MOD_APN_CFG_BZ 						(MOD_LOST_VAL_BZ+2) 
#define MOD_LOW_FLOW_CFG_BZ 			(MOD_APN_CFG_BZ+2) 
#define MOD_HIGH_FLOW_CFG_BZ			(MOD_LOW_FLOW_CFG_BZ+2) 
#define MOD_NOGAS_CFG_BZ					(MOD_HIGH_FLOW_CFG_BZ+2) 
#define MOD_UPLOAD_CFG_BZ					(MOD_NOGAS_CFG_BZ+2) 
#define MOD_FREEZE_CFG_BZ 				(MOD_UPLOAD_CFG_BZ+2) 
#define MOD_KEYCFG_CFG_BZ					(MOD_FREEZE_CFG_BZ+2) 
#define MOD_VALVE_LEAK_CFG_BZ 		(MOD_KEYCFG_CFG_BZ+2) 
#define MOD_COVER_DETECT_BZ 			(MOD_VALVE_LEAK_CFG_BZ+2) 
#define MOD_YEAR_MONTE_HIST_BZ 		(MOD_COVER_DETECT_BZ+2) 
#define FLOW_CORR_ADDR_BZ		 			(MOD_YEAR_MONTE_HIST_BZ+2)
#define MOD_UPLOAD_FREE_BZ 				(FLOW_CORR_ADDR_BZ+2)
#define MOD_VALVE_CTRL_BZ 				(MOD_UPLOAD_FREE_BZ+2)
#define IDX_HOUR_ADDR_BZ   				(MOD_VALVE_CTRL_BZ +2) 
#define IDX_DAY_ADDR_BZ   				(IDX_HOUR_ADDR_BZ+2)  
#define IDX_MONTH_ADDR_BZ   			(IDX_DAY_ADDR_BZ+2) 
#define IDX_EVENT_ADDR_BZ   			(IDX_MONTH_ADDR_BZ+2)  


#define MOD_BZ_END								(IDX_EVENT_ADDR_BZ)									



#define MOD_PARAM_TIME_BZ 				(IDX_EVENT_ADDR_BZ+2) 
#define MOD_CRC_ADDR_BZ								(MOD_PARAM_TIME_BZ+2)								
#define MOD_CRC_ADDR									(MOD_CRC_ADDR_BZ+2)									

#define MOD_PARAM_DEVMODEL				(MOD_CRC_ADDR+2) 
#define MOD_PARAM_ID							(MOD_PARAM_DEVMODEL+4) 
#define TM_CL_EN									(MOD_PARAM_ID+9)
#define MOD_VALVE_STATUS					(TM_CL_EN+7)

#define MOD_PARAM_TIME 				(MOD_VALVE_STATUS+VALVE_STATE_LEN) 
#define MOD_PARAM_IP 				(MOD_PARAM_TIME+4)

#define MOD_PCOMP_EN		 				(MOD_PARAM_IP+NET_SERVER_CFG_LEN)

#define MOD_LOST_VAL 						(MOD_PCOMP_EN+3) 

#define MOD_APN_CFG 						(MOD_LOST_VAL+LOST_VALVE_T_LEN)


#define MOD_LOW_FLOW_CFG 						(MOD_APN_CFG+APN_CFG_LEN)


#define MOD_HIGH_FLOW_CFG 						(MOD_LOW_FLOW_CFG+LOW_FLOW_CFG_LEN)

#define MOD_NOGAS_CFG										(MOD_HIGH_FLOW_CFG+HIGH_FLOW_CFG_LEN)
#define MOD_UPLOAD_CFG						 	  (MOD_NOGAS_CFG+NO_GAS_CFG_LEN)


#define MOD_FREEZE_CFG 							(MOD_UPLOAD_CFG+UPLOAD_CFG_LEN)


#define MOD_KEYCFG_CFG  						(MOD_FREEZE_CFG+FREEZE_CFG_LEN)


#define MOD_VALVE_LEAK_CFG    							(MOD_KEYCFG_CFG+KEYCFG_CFG_LEN)


#define MOD_COVER_DETECT 									(MOD_VALVE_LEAK_CFG+VALVE_LEAK_CFG_LEN)


#define MOD_YEAR_MONTE_HIST 							(MOD_COVER_DETECT+COVER_DETECT_CFG_LEN)
#define FLOW_CORR_ADDR		 							(MOD_YEAR_MONTE_HIST+YEAR_MONTH_HIST_LEN)
#define MOD_UPLOAD_FREE 							(FLOW_CORR_ADDR+FLOW_CORR_LEN)
#define MOD_VALVE_CTRL									(MOD_UPLOAD_FREE+NET_UPLOAD_FREE_LEN)
#define MOD_PARAM_END 							(MOD_VALVE_CTRL+VALVE_CTRL_LEN)

#define IDX_HOUR_ADDR   	(MOD_PARAM_END+1)  


#define IDX_DAY_ADDR   		(IDX_HOUR_ADDR+LOG_HOUT_LEN)  


#define IDX_MONTH_ADDR   	(IDX_DAY_ADDR+LOG_HOUT_LEN)  


#define IDX_EVENT_ADDR   	(IDX_MONTH_ADDR+LOG_HOUT_LEN)  

#define ADDR_HIST_HOUR_MAX	2161UL	
#define ADDR_HIST_HOUR      (IDX_EVENT_ADDR+LOG_HOUT_LEN)  
#define ADDR_HIST_HOUR_END  (ADDR_HIST_HOUR+(ADDR_HIST_HOUR_MAX*LOG_DAILY_LEN))

#define ADDR_HIST_DAY_MAX		181UL  
#define ADDR_HIST_DAY       (ADDR_HIST_HOUR_END+1)   
#define ADDR_HIST_DAY_END		(ADDR_HIST_DAY+(ADDR_HIST_DAY_MAX*LOG_DAILY_LEN))

#define ADDR_MONTH_DAY_MAX		255UL  
#define ADDR_MONTH_DAY       (ADDR_HIST_DAY_END+1)    
#define ADDR_MONTH_DAY_END		(ADDR_MONTH_DAY+(ADDR_MONTH_DAY_MAX*LOG_DAILY_LEN))

#define ADDR_EVENT_MONTH_MAX 300UL  
#define ADDR_EVENT_MONTH     (ADDR_MONTH_DAY_END+1)    
#define ADDR_EVENT_MONTH_END (ADDR_EVENT_MONTH +(ADDR_EVENT_MONTH_MAX*EVENTERR_LEN))


typedef void (*drv_valve_st_t)(uint8_t val);
void drv_valve_st_register_cb(drv_valve_st_t cb);
bool Eeprom_TxStore_flow(void);
bool Eeprom_Store(uint8_t cmd);
bool saveEvent(uint8_t errCode);
uint8_t fram_find_end_addr(uint8_t js, uint32_t endTime, uint32_t *outAddr);
void MonthHistory_Push(const uint8_t time[2],const uint64_t volFlow);
uint8_t fram_RX_by_time_range(const uint8_t js,uint32_t *addr, uint32_t startTime, uint32_t endTime, FlowDataSva *tempFlow);
bool readFreezeData(uint32_t *addr,FlowDataSva *flow_data);
bool read_saveEvent(uint32_t addr,uint8_t errCode[6]);
uint32_t getEveAddr(void);
uint32_t retAddr(void);
uint8_t EEPROM_ReadParam(void); //参数读取
bool EEPROM_FactoryReset(void) ;
bool Eeprom_Tx_Dismount(void);
bool Eeprom_Tx_CRC16(uint16_t crc);
bool getTxCrc(void);
uint16_t Eeprom_Rx_CRC(void);
bool rxBzw(uint32_t addr);
bool txBzw(uint32_t addr);
#endif