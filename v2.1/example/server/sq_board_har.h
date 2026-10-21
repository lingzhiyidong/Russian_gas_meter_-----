#ifndef __SQ_BOARD_HAR_H__
#define __SQ_BOARD_HAR_H__
#include "stdbool.h"
#include "ddl.h"

//基表数据帧宽度
#define UMU_DATA_LEN 28U

typedef struct {
	uint8_t rxBuf[90]; 
	uint8_t rxLen;
	uint8_t rxDataLen;
	uint8_t har;//帧头
}UMU_RxData_t;


extern  UMU_RxData_t u_rxData_t;


typedef void (*drv_umu_t)(void);

//数据就绪回调
void drv_umu_register_cb(drv_umu_t cb);

//串口初始化 
void Umu_LpUartCfg(void);

//数据发送
void Umu_TxData(uint8_t *data,uint8_t len);


#endif