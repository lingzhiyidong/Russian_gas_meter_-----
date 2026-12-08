#ifndef __HOST_PC_HAR_H__
#define __HOST_PC_HAR_H__
#include "stdbool.h"
#include "ddl.h"

//基表上位机========================================================
typedef struct __packed
{
    uint8_t        frame_head;  // ??
    uint8_t        *rx_data;
		uint8_t 			 rxLen;
    uint8_t 			 rxDataLen;
} Upload_t;

extern Upload_t upData;


typedef void (*drv_upload_t)(void);
void Up_Dev_Init(uint8_t *data,drv_upload_t cb);
void Host_Pc_Init(void);
void Host_Pc_Close(void);
void Host_PcTx(uint8_t *data,uint16_t len);
void RiEn(void);
bool irTimeEn(void);
#endif