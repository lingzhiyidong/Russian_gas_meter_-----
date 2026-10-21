#ifndef __NET_HAR_H__
#define __NET_HAR_H__
#include "stdbool.h"
#include "ddl.h"



void uart1Tx(uint8_t *data,const uint16_t len);
typedef void (*drv_net_t)(uint8_t len);
void drv_net_register_cb(drv_net_t cb);
void ec800Close(void);
void Uart1_Cfg(void);
void NB_CTLInit(uint8_t *data);
#endif