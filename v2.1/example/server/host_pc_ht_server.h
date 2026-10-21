#ifndef __HOST_PC_HT_SERVER_H__
#define __HOST_PC_HT_SERVER_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：host_pc_ht_server.h
 * 作用：上位机 / 掌机 / 网络（EC800 模组）这一层的"服务器业务"接口 ——
 *       收帧解析、命令分发、联网状态机、冻结数据读取。
 * 说明：真正的命令码分发表 CmdTable_up 在库文件 comm_ht_server.o 里
 *       （见 comm_ht_server.h），这里只是外围控制与状态机。
 * =========================================================================*/

/* 上位机/红外帧的收发上下文（全局实例 host_ht，.bss 段）
 * 布局要点（解析代码是按字节偏移硬编码访问的，改动此结构需同步改代码）：
 *   ht_RxData[128] @0    原始帧
 *   ht_RxLen       @128  本帧总长度
 *   ht_rx_dataLen  @129  拷给协议层的数据长度（固定 0x80）
 *   ht_RxRE        @138  0=无数据 1=有一帧待处理 */
typedef struct {
	uint8_t ht_RxData[128];         /* 接收缓冲区：存一整帧原始数据 */
	uint8_t ht_RxLen;               /* 本帧的总字节数（用于算 CRC 位置） */
	uint8_t ht_rx_dataLen;          /* 拷给协议层的数据长度（固定 128） */
	
	uint8_t *ht_TxData;             /* 发送缓冲区指针（指向 upCom.tx_buf） */
	uint16_t ht_TxLen;              /* 发送数据长度 */
	uint8_t ht_RxRE;//0=无数据，1=有数据   /* 帧就绪标志，串口中断置 1、解析后清 0 */
	
	
	uint32_t mid;//流水号              /* 帧内流水号（帧第 5~8 字节大端反转） */
	uint8_t comVer;//版本号            /* 协议版本号 */
	uint8_t cmdCode;//命令码           /* 命令码，帧内第 19 字节（头 0x68 时） */
	
}Host_Ht_Data_t;

/* 上面这个结构的全局实例（在库 host_pc_ht_server.o 里定义） */
extern Host_Ht_Data_t host_ht;

/* 把基表数据打包成"基表数据帧"发给上位机
 * data : 基表原始帧
 * len  : 字节数 */
void sendBaseData(uint8_t *data,const uint8_t len);

/* 启动上位机/红外通讯窗口：
 *   打开 UART0（PB6/PB7，2400 8N1）+ 使能 PB5 接收
 *   注册收帧回调 Host_ParseFrame
 * 由 cmd_keyRun()（按键）或 cmd_logicJudge() 调用；
 * 窗口约 2 分钟无有效帧就由 Host_Ht_End() 关闭。 */
void Host_Ht_Start(void);

/* 解析一帧上位机数据并分发给命令处理函数
 * 返回 1=处理了有效帧（需要回包）  0=没有帧/CRC 错/被过滤
 * 内部流程：校验 CRC16 → 按帧头(0x68/0xAB/0xA8)取命令码 → Up_Command() 查表分发
 *          → 需要时调用 Host_PcTx 回包 */
bool Host_ParseFrame(void);

/* 关闭上位机/红外通讯窗口：关中断、关时钟、引脚恢复成最省电的输入态 */
void Host_Ht_End(void);

/* 查询当前是否有网络数据待处理
 * 返回 true=有网络下行数据，false=没有 */
bool getNetDataEn(void);

/* LCD 刷新回调类型（无参） */
typedef void (*drv_lcd_refr_t)(void);
/* 注册 LCD 刷新回调（callbackInit() 里注册一次） */
void drv_lcd_refr_register_cb(drv_lcd_refr_t cb);

/* 通讯状态机复位到初始态（DEV_STATE_INIT），准备重新联网 */
void ComStateInit(void);

/* 跑一轮联网状态机（AT 指令序列 / TCP 连接 / 数据收发）
 * 返回 true=本轮工作完成（上层据此清 cmd_net 标志），false=还在进行中 */
bool Net_Run(void);

/* 冻结数据读取回调类型（无参） */
typedef void (*drv_FreeData_t)(void);
/* 注册冻结数据读取回调（callbackInit() 里注册一次） */
void drv_FreeData_register_cb(drv_FreeData_t cb);

/* 读取一条冻结数据并准备上传
 * 返回 true=还读到了新数据（继续），false=读完了 */
bool Read_FreezeData(void);

/* 关闭 EC800 模组（进低功耗/关机前调用）
 * 返回 true=关闭成功 */
bool ec800mClose(void);
#endif
