#ifndef __UMU_DATA_H__
#define __UMU_DATA_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：umu_data.h
 * 作用：燃气表运行数据的**核心数据结构** —— 表状态位、基表数据帧 fst、
 *       基表发送缓存 framBuf、状态位读写接口。
 * 定位：fst 是整机的中枢变量（RAM 固定地址 0x2000003E，.data 段），
 *       流量/温度/压力/电池电压都从基表帧解析进这里，LCD 和上报都从这里取。
 * 状态位：fst.status（偏移 0x22，RAM 0x20000060）用下面的 ZT1_xxx 掩码；
 *         ZT1_Set/Clr/Chk 三个函数操作的就是它。
 * =========================================================================*/

/* ============ bit_zt1 表状态位掩码（源寄存器）============ */
/* 下面是 fst.status 这个 16 位状态字的各个位定义；
 * 某个位一旦被 setState() 置起，就会按 err_server.h 里的 ACT_xxx 执行动作 */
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
/* 整机运行数据（全局实例 fst，RAM 0x2000003E，共 49 字节）
 * 变量名带 __attribute__((packed)) 是必须的 —— 它要和基表帧的字节布局严格对应，
 * 同时也是 EEPROM 里参数区的存储格式，改动会牵连 EEPROM 兼容性。
 * 注意单位标注里的"1字节/3字节"其实是帧内原始字节数，这里都放大成了 32 位。 */
typedef struct __attribute__ ((packed))
{
    uint64_t accuWrkCond;    		// 8字节  工况累积量 0.01L（未做温压修正的实际体积）
    uint32_t  wrkQusm;      		// 1字节  工况瞬时流量 0.01L/h
    uint64_t accuStdCond;      	// 8字节  标况累积量 0.01L（换算到标准状态，计费按这个）
    uint32_t  stdQusm;        	// 3字节  标况瞬时流量 0.01L/h
    uint16_t soundSpeed;      	// 2字节  声速 0.1m/s（超声波传播速度，可反映气质变化）
    uint16_t temperature;     	// 2字节  温度 0.01℃ (最高位符号位)
    uint16_t pressure;        	// 2字节  压力 0.01kPa
    uint16_t ibat;           		// 2字节  内电池电压 0.01V（LCD bat2 显示这个）
    uint16_t ebat;           		// 2字节  外电池电压 0.01V（LCD bat1 显示这个）
		uint16_t  status;         	// 2字节  表状态：位定义见上面 ZT1_xxx（RAM 0x20000060）
	
		uint8_t val_bit;						//基表状态（基表自己上报的原始状态字节）
		uint8_t pulse_on;						//脉冲开启判断：0=关闭，1=开启（计量标定模式用）
		uint8_t neg_flow_cnt;				//负流量次数 ，超过4次判断为负流量
		uint8_t pos_flow_cnt;				//正流量次数，大于1次才开始计算
		uint32_t oldTime;						//毫秒时间计算（上一次数据处理的时间戳）
		bool data_rdy;							//数据就绪（有新的一帧基表数据待处理）
		bool pulseSw;					 			//脉冲开关（标定时的脉冲输出使能）
	
		bool dismount_test_sta;			//拆表检测 false:不检查，true:开始检测
	
		uint8_t maxFlowCnt;					//大流量次数，1分钟关阀
		uint8_t minFlowCnt;					//小流量磁场，1分钟关阀
} FrameStruct_t;

/* 上面这个结构的全局实例（在 umu_data.c 里定义，.data 段） */
extern FrameStruct_t fst;

//fst.stdQusm
//发送缓存
/* 基表串口发送缓存（全局实例 framBuf） */
typedef struct {
	bool framEn;		//发送使能（true=有数据要发）
	bool isIdle;//空闲判断 0=空闲，1=忙碌   /* 忙标志：上一帧还没发完时不要覆盖缓冲 */
	uint8_t txData[100];  /* 待发送的数据（协议帧内容） */
	uint8_t txLen;        /* 待发送的字节数 */
}FramBuf_t;
/* 上面这个结构的全局实例（在 umu_data.c 里定义） */
extern FramBuf_t framBuf;

//framBuf.isIdle

/* 置位表状态位（mask 为 ZT1_xxx 掩码，可多位或起来）
 * 注意：这三个函数只动 fst.status 的比特，不触发动作；
 *       需要"置位并执行关阀/上报"请用 err_server 的 setState()。 */
void ZT1_Set(uint16_t mask);
/* 清除表状态位（mask 为 ZT1_xxx 掩码） */
void ZT1_Clr(uint16_t mask);
/* 查询表状态位是否置起，返回 true=已置起 */
bool ZT1_Chk(uint16_t mask);

/* 计量确认：判断当前表况是否允许"按用气量正常计量/允许开阀"
 * 返回 false 的情况包括：超声波计量故障、开盖报警、二级低电（任一处于置起状态）
 * 开阀流程里先用它做一次许可判断。 */
bool Meter_Confirm(void);
#endif
