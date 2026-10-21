#ifndef __RS485_DRIVER_H__
#define __RS485_DRIVER_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：RS485_driver.h
 * 作用：RS485 总线通讯驱动（低功耗串口 LPUART0 + 收发方向控制）。
 * =========================================================================*/

/* RS485 串口（LPUART0）初始化：波特率、引脚复用、收发方向脚 */
void App_LpUart0Cfg(void);

/* RS485 发送一帧数据
 * data : 待发数据
 * len  : 字节数 */
void rs485Tx(uint8_t *data,uint8_t len);

/* 报警关阀动作：驱动阀门关闭并按协议回一帧状态
 * 返回 0=成功  非 0=失败/无需动作 */
uint8_t alarmCloseValve(void);

/* 把当前阀门状态通过 RS485 上报
 * valveZt : 阀门状态字（见 valve_server.c 的定义，0=开阀 1=关阀） */
void alarmValveTx(uint8_t valveZt);
#endif
