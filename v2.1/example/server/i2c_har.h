#ifndef __I2C_HAR_H__
#define __I2C_HAR_H__
#include "stdbool.h"
#include "ddl.h"

void Soft_I2C_Init(void);
bool EEPROM_Read(uint32_t addr, uint8_t *buf, uint16_t len);
bool EEPROM_Write(uint32_t addr, uint8_t *buf, uint16_t len);
void Soft_I2C_Init(void);

#endif