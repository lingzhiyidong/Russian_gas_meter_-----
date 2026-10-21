#ifndef __KEY_HAR_H__
#define __KEY_HAR_H__
#include "stdbool.h"
#include "ddl.h"

typedef void (*drv_key_t)(void);
void drv_key_register_cb(drv_key_t cb);
uint8_t getKeyFlag(uint8_t *keyTime);
void App_UserKeyInit(void);
void drv_coverDet_cb(drv_key_t cb);
bool getCoverDet(void);
#endif