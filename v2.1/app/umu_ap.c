#include "umu_ap.h"
#include "umu_data.h"
#include "common_util.h"
#include "params_data.h"


static const  uint8_t u_devp[9] =
{
	10,//未定义默认值
	10,//G1.6
	10,//G2.5
	10,//G4
	10,//G6
	100,//G10
	100,//G16
	100,//G25
	100//G40
};

//获取流量/温度/压力数据
//返回值：0=数据正常；1=校验错误;2=数据为0；3=指针错误
uint8_t getUmuData_ap(uint8_t *data,const uint8_t dataLen)
{
	if(data==NULL) return 3;
	if(dataLen==0) return 2;
	uint8_t rcc = 0;
	for(uint8_t i=0;i<dataLen-1;i++)
	{
		rcc^=data[i];
	}	
	if(rcc!=data[dataLen-1])
	{
		return 1;
	}	
		uint8_t bs = u_devp[g_dev_info.model];
		uint32_t tempData =   ((uint32_t)data[1] << 24) |
													((uint32_t)data[2] << 16) |
													((uint32_t)data[3] <<  8) |
													((uint32_t)data[4]);
	
	fst.accuWrkCond =(uint64_t)tempData*bs;//工况累积量
							tempData =((uint32_t)data[5] << 16) |
												((uint32_t)data[6] << 8)  |
												((uint32_t)data[7]);
	fst.wrkQusm = tempData*bs; //工况瞬时流量
	
					 tempData =   ((uint32_t)data[8] << 24) |
												((uint32_t)data[9] << 16) |
												((uint32_t)data[10] <<  8) |
												 ((uint32_t)data[11]);	
	fst.accuStdCond = (uint64_t)tempData*bs; //标况累积量
							tempData =((uint32_t)data[12] << 16) |
												((uint32_t)data[13] << 8)  |
												((uint32_t)data[14]);	
	
	fst.stdQusm = tempData*bs; //标况瞬时流量

							tempData =((uint32_t)data[15] << 8) |
												((uint32_t)data[16]);	
	fst.soundSpeed = tempData; //声速
	

	fst.temperature = bytes_to_temperature(&data[17]); //温度
	
										uint16_t	tempWd =((uint16_t)data[19] << 8) |
															((uint16_t)data[20]);	
															
	fst.pressure=tempWd; //压力
											tempWd =((uint16_t)data[21] << 8) |
															((uint16_t)data[22]);	
	fst.ibat=tempWd/10;
											tempWd =((uint16_t)data[23] << 8) |
															((uint16_t)data[24]);	
	fst.ebat=tempWd/10;	
	fst.val_bit = data[25];	
	return 0;
}









































