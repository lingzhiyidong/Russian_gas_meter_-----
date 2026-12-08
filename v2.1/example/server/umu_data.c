#include "umu_data.h"

FrameStruct_t fst={
	.accuWrkCond=0,
	.accuStdCond=0,
	.data_rdy=0,
	.ebat=0,
	.ibat=0,
	.maxFlowCnt=0,
	.minFlowCnt=0,
	.neg_flow_cnt=0,
	.oldTime=0,
	.pos_flow_cnt=0,
	.pressure=10132, 
	.pulseSw=0,
	.soundSpeed=0,
	.stdQusm=0,
	.temperature=6000,
	.wrkQusm=0,
	.status=0,
	.dismount_test_sta= false 
};

//fst.accuWrkCond
FramBuf_t framBuf={0};
/*====================================================================*/

inline void ZT1_Set(uint16_t mask)
{
    fst.status |= mask;
}


inline void ZT1_Clr(uint16_t mask)
{
    fst.status &= ~mask;
}

inline bool ZT1_Chk(uint16_t mask)
{
    return (fst.status & mask);
}


bool Meter_Confirm(void)
{

	if(ZT1_Chk(ZT1_ULTRA_FAULT)) return false; 
	if(ZT1_Chk(ZT1_COVER_ALARM)) return false; 
	if(ZT1_Chk(ZT1_LOW_BAT_2))return false; 
	return true;
}