#ifndef __NET_HAR_H__
#define __NET_HAR_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：net_har.h
 * 作用：NB-IoT / 4G 通讯模组（EC800）串口 HAL 接口。
 * =========================================================================*/

/* 通过模组串口（UART1）发送数据
 * data : 待发数据
 * len  : 字节数 */
void uart1Tx(uint8_t *data,const uint16_t len);

/* 模组收到一帧完整数据后的回调，len = 本次收到的字节数 */
typedef void (*drv_net_t)(uint8_t len);

/* 注册模组收数据回调（callbackInit() 里注册一次） */
void drv_net_register_cb(drv_net_t cb);

/* 关闭模组串口 / 进入低功耗状态（关机前调用） */
void ec800Close(void);

/* 模组串口（UART1）初始化：引脚复用、波特率、收发中断 */
void Uart1_Cfg(void);

/* 网络控制块初始化
 * data : 传入 UpCommObj（upCom）指针，作为网络收发上下文 */
void NB_CTLInit(uint8_t *data);
#endif
