#ifndef __SQ_BOARD_HAR_H__
#define __SQ_BOARD_HAR_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：sq_board_har.h
 * 作用：基表（超声波计量板）串口 HAL —— 负责逐字节收帧、判帧头、判帧长，
 *       收满一帧后通过回调通知业务层。
 * 帧规则：帧头 0x02 的帧，收满 28 字节（UMU_DATA_LEN）算一帧完整；
 *         帧头 0x68 的帧，第 2 字节为长度。
 * =========================================================================*/

//基表数据帧宽度
/* 基表"数据帧"的固定字节数（帧头 0x02 那一类），收满这么多才置数据就绪 */
#define UMU_DATA_LEN 28U

/* 基表接收缓冲与控制块 */
typedef struct {
	uint8_t rxBuf[90];              /* 接收缓冲区，逐字节累加原始数据帧 */
	uint8_t rxLen;                  /* 当前已收到的字节数（未满一帧时使用） */
	uint8_t rxDataLen;              /* 上一帧完整数据的实际长度（供解析使用） */
	uint8_t har;                    /* 已收完那一帧的帧头（0x02=基表数据帧，0x68=其它） */
}UMU_RxData_t;


/* 上面这个结构的全局实例（在 sq_board_har.c 里定义，.bss 段）
 * 业务层通过它拿原始帧：u_rxData_t.har / .rxBuf[] / .rxDataLen */
extern  UMU_RxData_t u_rxData_t;


/* 一帧数据收完后的回调函数类型（无参，数据从 u_rxData_t 里取） */
typedef void (*drv_umu_t)(void);

//数据就绪回调
/* 注册上面的回调（callbackInit() 里注册一次，实际会触发 cmd_flowSync） */
void drv_umu_register_cb(drv_umu_t cb);

//串口初始化
/* 基表串口初始化：引脚复用、波特率、接收中断（上电时由 sysinit 调用） */
void Umu_LpUartCfg(void);

//数据发送
/* 向基表发送数据
 * data : 待发数据
 * len  : 字节数 */
void Umu_TxData(uint8_t *data,uint8_t len);


#endif
