#ifndef __CAP_HAR_H__
#define __CAP_HAR_H__
#include "stdbool.h"
#include "ddl.h"

typedef struct{
  uint16_t ADC_value_K;             //检测电压					
	uint16_t ADC_value_C;             //电容电压
	bool adcEn;									//外电 	//内电

}ADCDATA_TypeDef;

extern  ADCDATA_TypeDef ADCdata;

//电容管理
void capEn(void);
void capDn(void);
void cap_har_init(void);
void SWD_PinRemap(uint8_t num);
void BatUnplugCheck_Init(void);
#endif