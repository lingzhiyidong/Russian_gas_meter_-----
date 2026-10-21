#ifndef __HOST_PC_HT_SERVER_H__
#define __HOST_PC_HT_SERVER_H__
#include "stdbool.h"
#include "ddl.h"

typedef struct {
	uint8_t ht_RxData[128];
	uint8_t ht_RxLen;
	uint8_t ht_rx_dataLen;
	
	uint8_t *ht_TxData;
	uint16_t ht_TxLen;
	uint8_t ht_RxRE;//0=无数据，1=有数据
	
	
	uint32_t mid;//流水号
	uint8_t comVer;//版本号
	uint8_t cmdCode;//命令码
	
}Host_Ht_Data_t;

extern Host_Ht_Data_t host_ht;
void sendBaseData(uint8_t *data,const uint8_t len);
void Host_Ht_Start(void);
bool Host_ParseFrame(void);
void Host_Ht_End(void);
bool getNetDataEn(void);
typedef void (*drv_lcd_refr_t)(void);
void drv_lcd_refr_register_cb(drv_lcd_refr_t cb);
void ComStateInit(void);
bool Net_Run(void);
typedef void (*drv_FreeData_t)(void);
void drv_FreeData_register_cb(drv_FreeData_t cb);
bool Read_FreezeData(void);
bool ec800mClose(void);
#endif