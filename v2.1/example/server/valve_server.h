#ifndef __VALVE_SERVER_H__
#define __VALVE_SERVER_H__
#include "stdbool.h"
#include "ddl.h"

uint8_t  ValveCtrl(uint8_t val);
typedef void (*drv_valve_netUp_t)(void);
void drv_valve_netUp_register_cb(drv_valve_netUp_t cb);
uint8_t valve_po_ctrl(uint8_t val);
void valveClose_Ctrl(void);
#endif