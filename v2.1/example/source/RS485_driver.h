#ifndef __RS485_DRIVER_H__
#define __RS485_DRIVER_H__
#include "stdbool.h"
#include "ddl.h"


void App_LpUart0Cfg(void);
void rs485Tx(uint8_t *data,uint8_t len);
uint8_t alarmCloseValve(void);
void alarmValveTx(uint8_t valveZt);
#endif