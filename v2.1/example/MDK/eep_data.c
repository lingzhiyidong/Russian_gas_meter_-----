#include "eep_data.h"
#include "eeprom_driver.h"

static bool eepromEn = false;
IndexEntry indexEn={
	.index.prevPrev =0
};
void eepOpen(void)
{
	if(!eepromEn)
	{
		EEPROM_WP_Enable();	
		eepromEn = true;
	}
}
void eepClose(void)
{
	if(eepromEn)
	{
		EEPROM_WP_C();	
		eepromEn = false;		
	}
}

//数组写入
bool writeData(uint16_t addr,uint8_t *data,uint8_t len)
{
		eepOpen();
		delay1ms(20);
		bool retBool = EEPROM_WriteArray(addr,data,len);
		eepClose();
		return retBool;
}

bool writeDataNO(uint16_t addr,uint8_t *data,uint8_t len)
{
		eepOpen();
		delay1ms(20);
		bool retBool = EEPROM_WriteArray(addr,data,len);
		return retBool;
}
//数组读出
void readData(uint16_t addr,uint8_t *data,uint8_t len)
{
		eepOpen();
		delay1ms(20);
		EEPROM_ReadArray(addr,data,len);
		eepClose();
}
void readDataNO(uint16_t addr,uint8_t *data,uint8_t len)
{
		eepOpen();
		delay1ms(20);
		EEPROM_ReadArray(addr,data,len);
}
/*==========================================================================================*/
//流量数据存储
static uint32_t eepJs =0;
static uint32_t flowAddr=FLOW_DATA_ADDR;////数据地址
void setFlowAddr(uint32_t jsData,uint8_t temp)
{
	eepJs = jsData;
	flowAddr = FLOW_DATA_ADDR+(temp*TDATA_LENGTH_LEN);
}

void flowDataStore(UMU_FlowData *flow)
{
	Flow_EEP flow_eep;
	flow_eep.flow.gkFlow = flow->workAccFlow;
	flow_eep.flow.bkFlow = flow->stdAccFlow;
	flow_eep.flow.gkFlow_F = flow->revWorkAccFlow;
	flow_eep.flow.bkFlow_F = flow->revStdAccFlow;
	flow_eep.flow.bzw = EEPBZW;
	flow_eep.flow.jym =0;
	
	for(uint8_t i=0;i<TDATA_LENGTH_LEN-1;i++)
	{
		flow_eep.flow.jym^= flow_eep.data[i];
	}
	writeData(FLOW_DATA_ADDR,flow_eep.data,TDATA_LENGTH_LEN);//写数据
}

//流量数据读取
void readFlowData(UMU_FlowData *flow)
{

	Flow_EEP flow_eep;
	uint8_t BZW =0;
	for(uint8_t i=0;i<2;i++)
	{
		readDataNO(FLOW_DATA_ADDR,flow_eep.data,TDATA_LENGTH_LEN);
		if(flow_eep.flow.bzw == EEPBZW)
		{
			uint8_t jyw =0;
			for(uint8_t j=0;j<TDATA_LENGTH_LEN-1;j++)
			{
				jyw ^= flow_eep.data[j];
			}

			if(jyw == flow_eep.flow.jym)
			{		
				BZW =1;
			}
			break;
		}
	}

	if(BZW!=0)
	{
	 flow->workAccFlow = flow_eep.flow.gkFlow;
	 flow->stdAccFlow = flow_eep.flow.bkFlow;
	 flow->revWorkAccFlow = flow_eep.flow.gkFlow_F;
	 flow->revStdAccFlow = flow_eep.flow.bkFlow_F;		
	}else
	{
	 flow->workAccFlow = 0;
	 flow->stdAccFlow = 0;
	 flow->revWorkAccFlow = 0;
	 flow->revStdAccFlow = 0;		
	}
}

//读取索引数据
void readIndexData(void)
{
	IndexEntry tempInxdex;
	uint8_t BZW =0;
	for(uint8_t i=0;i<2;i++)
	{
		readDataNO(INDEX_START_ADDR ,tempInxdex.data,INDEX_EN_LEN);
		if(tempInxdex.data[0] ==0xFF&&tempInxdex.data[1] == 0xFF) break;
		uint8_t jyw =0;
		for(uint8_t j=0;j<INDEX_EN_LEN-1;j++)
		{
			jyw ^= tempInxdex.data[j];
		}
		if(jyw == tempInxdex.index.jym)
		{		
			BZW =1;
			break;
		}
	}
	if(BZW!=0)
	{
		for(uint8_t i=0;i<INDEX_EN_LEN;i++)
		{
			indexEn.data[i] = tempInxdex.data[i];
		}
	}else
	{
		indexEn.index.prevPrev =0;
	}
}

//================================================================================================
//标定参数写入
bool WriteCal(uint8_t *data,uint8_t len)
{
	uint8_t BZW = EEPBZW;
	bool retBool = writeDataNO(PL_START_ADDR_BZW,&BZW,1);
	if(!retBool) return false;
	uint8_t jyw =0;
	for(uint8_t i=0;i<len-1;i++)
	{
		jyw ^= data[i];
	}
	data[len-1] = jyw;
	retBool = writeData(PL_START_ADDR,data,len);
	return retBool;
}
//清楚标定
void calClose(void)
{
	uint8_t BZW =0;
	writeData(PL_START_ADDR_BZW,&BZW,1);	
	UMUflow.bdOn=0;
}

//获取标定参数
void readCal(uint8_t *data,uint8_t len)
{
	uint8_t BZW = 0;
	uint8_t retData =0;//1成功，0失败
	for(uint8_t i=0;i<2;i++)
	{
		BZW =0;
		readDataNO(PL_START_ADDR_BZW,&BZW,1);	
		if(BZW == EEPBZW)
		{
			retData=1;
			break;
		}
	}	
	
	if(retData ==0)
	{
		for(uint8_t i=0;i<len;i++)
		{
			data[i] =0;
		}
		UMUflow.bdOn = 0;
		return;
	}
	
	readDataNO(PL_START_ADDR,data,len);	
}

//保存版本号
bool WriteVersion(uint8_t data)
{
	uint8_t BZW = EEPBZW;
	writeDataNO(VER_START_ADDR_BZW,&BZW,1);
	uint8_t jyw[2];
	jyw[0] = data;
	jyw[1] ^=data;
	writeDataNO(VER_START_ADDR ,jyw,2);
	uint8_t retData =0;//1成功，0失败
	for(uint8_t i=0;i<2;i++)
	{
		BZW =0;
		readDataNO(VER_START_ADDR_BZW,&BZW,1);	
		if(BZW == EEPBZW)
		{
			retData=1;
			break;
		}
	}	
	if(retData==0) return false;
		uint8_t temp[2];
		readData(VER_START_ADDR,temp,2);
		if(jyw[1]!= temp[1]) return false;
		if(temp[0]!= data) return false;
	return true;	
}

//读取版本号
uint8_t ReadVersion(void)
{
	uint8_t BZW = 0;
	uint8_t retData =0;//1成功，0失败
	for(uint8_t i=0;i<2;i++)
	{
		BZW =0;
		readDataNO(VER_START_ADDR_BZW,&BZW,1);	
		if(BZW == EEPBZW)
		{
			uint8_t temp[2]={0,1};
			readData(VER_START_ADDR,temp,2);
			return temp[0];
			break;
		}
	}	
	return 0;
}

























