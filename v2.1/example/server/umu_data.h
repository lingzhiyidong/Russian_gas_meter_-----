#ifndef __UMU_DATA_H__
#define __UMU_DATA_H__
#include "stdbool.h"
#include "ddl.h"
/* ============ bit_zt1 表状态位掩码（源寄存器）============ */
#define ZT1_LONG_NO_GAS      	(1U << 0)   /* BIT0  长时间不用气关阀   0x0001 */
#define ZT1_BIG_FLOW          (1U << 1)   /* BIT1  大流量关阀         0x0002 */
#define ZT1_POWER_STATE       (1U << 2)   /* BIT2  扣电状态           0x0004 */
#define ZT1_REMOTE_CLOSE      (1U << 3)   /* BIT3  远程关阀           0x0008 */
#define ZT1_ULTRA_FAULT       (1U << 4)   /* BIT4  超声波计量故障     0x0010 */
#define ZT1_LOW_BAT_2         (1U << 5)   /* BIT5  二级低电           0x0020 */
#define ZT1_LOW_BAT_1         (1U << 6)   /* BIT6  一级低电           0x0040 */
#define ZT1_VALVE_CLOSED      (1U << 7)   /* BIT7  阀门关             0x0080 */
#define ZT1_REVERSE_FLOW      (1U << 8)   /* BIT8  反向计量           0x0100 */
#define ZT1_SMALL_FLOW        (1U << 9)   /* BIT9  小流量故障         0x0200 */
#define ZT1_FORCE_OPEN        (1U << 10)  /* BIT10 强制开阀状态       0x0400 */
#define ZT1_LONG_NO_UPLOAD    (1U << 11)  /* BIT11 长时间不上传关阀   0x0800 */
#define ZT1_METER_REMOVED     (1U << 12)  /* BIT12 拆表               0x1000 */
#define ZT1_VALVE_FAULT       (1U << 13)  /* BIT13 阀门故障直通       0x2000 */
#define ZT1_COVER_ALARM       (1U << 14)  /* BIT14 开盖报警           0x4000 */
#define ZT1_LEAK_ALARM        (1U << 15)  /* BIT15 泄漏报警关阀       0x8000 */

// 基表数据帧结构体 
typedef struct __attribute__ ((packed))
{
    uint64_t accuWrkCond;    		// 8字节  工况累积量 0.01L
    uint32_t  wrkQusm;      		// 1字节  工况瞬时流量 0.01L/h
    uint64_t accuStdCond;      	// 8字节  标况累积量 0.01L
    uint32_t  stdQusm;        	// 3字节  标况瞬时流量 0.01L/h
    uint16_t soundSpeed;      	// 2字节  声速 0.1m/s
    uint16_t temperature;     	// 2字节  温度 0.01℃ (最高位符号位)
    uint16_t pressure;        	// 2字节  压力 0.01kPa
    uint16_t ibat;           		// 2字节  内电池电压 0.01V
    uint16_t ebat;           		// 2字节  外电池电压 0.01V
		uint16_t  status;         	// 1字节  表状态
	
		uint8_t val_bit;						//基表状态
		uint8_t pulse_on;						//脉冲开启判断：0=关闭，1=开启	
		uint8_t neg_flow_cnt;				//负流量次数 ，超过4次判断为负流量
		uint8_t pos_flow_cnt;				//正流量次数，大于1次才开始计算
		uint32_t oldTime;						//毫秒时间计算
		bool data_rdy;							//数据就绪
		bool pulseSw;					 			//脉冲开关
	
		bool dismount_test_sta;			//拆表检测 false:不检查，true:开始检测
	
		uint8_t maxFlowCnt;					//大流量次数，1分钟关阀
		uint8_t minFlowCnt;					//小流量磁场，1分钟关阀
} FrameStruct_t;

extern FrameStruct_t fst;

//fst.stdQusm
//发送缓存
typedef struct {
	bool framEn;		//发送使能
	bool isIdle;//空闲判断 0=空闲，1=忙碌
	uint8_t txData[100];
	uint8_t txLen;
}FramBuf_t;
extern FramBuf_t framBuf;

//framBuf.isIdle

void ZT1_Set(uint16_t mask);
void ZT1_Clr(uint16_t mask);
bool ZT1_Chk(uint16_t mask);

bool Meter_Confirm(void);
#endif