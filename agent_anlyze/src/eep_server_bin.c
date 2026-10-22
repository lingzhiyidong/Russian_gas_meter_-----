/* =============================================================================
 * 复原自：v2.1\example\MDK\HC32L17X.lib  →  eep_server_bin.o
 * 原文件名：../bin\eep_server_bin.c
 * 原编译机：D:\vs\Lbs_Jj\fdw_bin\v2.1\example\MDK
 * 编译器  ：Arm Compiler for Embedded 6.24 (armclang)，C99，Prefer Speed(≈-O1)
 * 大小    ：22 个 .text.* 节 / 3,780 字节 / 1,711 条指令，源码约 740+ 行
 *
 * ★ 本文件状态：**进行中 6/22**
 *   已完成：EEPROM_ReadParam(663) / rxBzw(35) / txBzw(44) /
 *           Eeprom_Rx_CRC(80) / getTxCrc(64) / retAddr(269) / getEveAddr(658)
 *   待复原：fram_TX_hour(118, 364 条) / fram_RX_by_time_range(353) /
 *           fram_find_end_addr(405) / fram_RX_by_count(484) / fram_FindAddrByTime(533) /
 *           saveEvent(586) / read_saveEvent(635) / MonthHistory_Push(683) /
 *           EEPROM_FactoryReset(740) / Eeprom_Tx_Year(88) / Eeprom_Rx_Year(97) /
 *           Eeprom_Tx_CRC16(72) / Eeprom_Tx_Upload_Free(54) /
 *           fram_Idx_RX(232) / readFreezeData(249)
 *
 * 标记约定：[复原] 确定 / [推测] 写法推测 / [行号占位] 原内容已丢失
 * ==========================================================================*/

#include "stdbool.h"
#include "ddl.h"
#include "eep_server.h"

/* 底层 EEPROM 读写（实现在 eep_har / i2c 层，这里只要原型） */
void EEPROM_Read (uint16_t addr, uint8_t *buf, uint16_t len);
void EEPROM_Write(uint16_t addr, uint8_t *buf, uint16_t len);

/* -----------------------------------------------------------------------------
 * 【1】EEPROM_ReadParam —— 空桩（源 663，4 字节）
 *
 * 机器码只有两条：`MOVS r0,#0 ; BX lr` → **永远返回 0，什么都不加载**。
 *
 * ★ 这是本工程里影响最大的一个"缺口"：
 *   `valveSt.valveState.valve_state` 上电后恒为 0，而库里 `cmd_logicJudge`
 *   驱动阀门要求它是 0x11/0x22/0x33 —— 这正解释了"正常运行中阀门永远不会被驱动"。
 * -------------------------------------------------------------------------- */
uint8_t EEPROM_ReadParam(void)                     /* [复原] 源 663 */
{
    return 0;                                     /* [复原] 0x00~0x02 */
}

/* -----------------------------------------------------------------------------
 * 【2】rxBzw —— 读 BZW 标志，判断是否为 0xABAC（源 35，40 字节）
 *
 *   机器码：
 *     v = 0;
 *     EEPROM_Read(addr, (uint8_t *)&v, 2);
 *     v = __REV16(v);                             -- 0x14：字节交换
 *     return (v == 0xABAC);                       -- 0x16~0x1C：加 0xFFFF5454 取零标志
 *
 *   为什么是 0xABAC：`txBzw()` 写进去的是 0xACAB，读回来按小端取出后要 REV16
 *   才是 0xABAC，两者互相对应。
 * -------------------------------------------------------------------------- */
bool rxBzw(uint32_t addr)                          /* [复原] 源 35 */
{
    uint16_t v = 0;                               /* [复原] 0x06~0x08 */
    EEPROM_Read((uint16_t)addr, (uint8_t *)&v, 2); /* [复原] 0x0A~0x0E */
    v = (uint16_t)((v >> 8) | (v << 8));          /* [复原] 0x14：REV16 */
    return (v == 0xABACu);                         /* [复原] 0x16~0x1C */
}

/* -----------------------------------------------------------------------------
 * 【3】txBzw —— 把 BZW 标志写成 0xACAB（源 44，24 字节）
 * -------------------------------------------------------------------------- */
bool txBzw(uint32_t addr)                          /* [复原] 源 44 */
{
    uint16_t v = 0xACABu;                         /* [复原] 0x06~0x08 */
    EEPROM_Write((uint16_t)addr, (uint8_t *)&v, 2); /* [复原] 0x0A~0x0C */
    return true;
}

/* -----------------------------------------------------------------------------
 * 【4】Eeprom_Rx_CRC —— 读 EEPROM 偏移 0x36 处的 2 字节 CRC（源 80，32 字节）
 *
 *   v 先预置成 0xFFFF（读失败时就是这个值），再读 0x36。
 * -------------------------------------------------------------------------- */
uint16_t Eeprom_Rx_CRC(void)                      /* [复原] 源 80 */
{
    uint16_t v = 0xFFFFu;                         /* [复原] 0x06~0x08 */
    EEPROM_Read(0x36, (uint8_t *)&v, 2);          /* [复原] 0x0A~0x10 */
    return v;                                     /* [复原] 0x14 */
}
