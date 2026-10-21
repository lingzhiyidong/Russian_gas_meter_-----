#ifndef __HOST_PC_HAR_H__
#define __HOST_PC_HAR_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：host_pc_har.h
 * 作用：基表/掌机上位机串口的 HAL 层（**注意是空壳，代码被注释掉了**）。
 * 现状：Win 版老代码；本工程实际用的是：
 *         红外/掌机  → example/server/host_pc_har.c（UART0 + PB6/PB7 2400bps 软串口）
 *         上位机协议 → example/server/comm_ht_server.h（命令码 0xC5 等）
 *       本头文件仅供老代码引用不出错。
 * =========================================================================*/

//基表上位机========================================================
/* 上位机接收上下文 */
typedef struct __packed
{
    uint8_t        frame_head;      /* 收完那一帧的帧头（0x68 普通帧 / 0xAB 掌机帧 / 0xA8） */
    uint8_t        *rx_data;        /* 指向接收缓冲区首地址（实际指向 host_ht.ht_RxData） */
		uint8_t 			 rxLen;         /* 当前已收字节数（未满一帧时使用） */
    uint8_t 			 rxDataLen;     /* 上一帧完整数据的实际长度 */
} Upload_t;

/* 上面这个结构的全局实例（在 host_pc_har.c 里定义） */
extern Upload_t upData;


/* 一帧数据收完后的回调类型（无参） */
typedef void (*drv_upload_t)(void);

/* 上位机/红外口初始化
 * data : 接收缓冲区首地址（传入 host_ht）
 * cb   : 收完一帧后的回调（传入 Host_ParseFrame） */
void Up_Dev_Init(uint8_t *data,drv_upload_t cb);
/* 打开上位机串口（UART0，PB6=TX 开漏 / PB7=RX 上拉，2400 8N1），并拉高 PB5 打开接收 */
void Host_Pc_Init(void);
/* 关闭上位机串口：关中断、关时钟、把 PB5/PB6/PB7 恢复成最省电的输入态 */
void Host_Pc_Close(void);
/* 通过上位机串口发送数据（轮询方式逐字节发）
 * data : 待发数据
 * len  : 字节数 */
void Host_PcTx(uint8_t *data,uint16_t len);
/* 打开接收使能（PB5 输出高） */
void RiEn(void);
/* 红外接收超时判断：距上次红外活动超过 4 秒就重新打开接收并返回 false，
 * 否则返回 true（由 Host_ParseFrame 每轮调用，用于决定是否处理本帧） */
bool irTimeEn(void);
#endif
