#ifndef __RCR16_UTIL_H__
#define __RCR16_UTIL_H__
#include "stdint.h"
#include "stdbool.h"

/* ===========================================================================
 * 文件：rcr16_util.h
 * 作用：标准 Modbus RTU CRC-16 工具（逐位计算，不查表）。
 * 注意：工程里其实有三套 CRC，别混用：
 *   1) 本文件 Crc16Modbus / Crc16Verify —— 逐位算，给外部协议用；
 *   2) common_util.h 的 Crc16Table            —— 查表算，通讯帧/EEPROM 记录用（53 处调用）；
 *   3) sysinit.c 的 Crc16Modbus_Bitwise       —— 只有固件完整性校验在用（静态函数）。
 *   三者算法相同（多项式 0xA001 反射、初值 0xFFFF），结果一致，只是实现方式不同。
 * =========================================================================*/

/**
 * @brief 计算 Modbus RTU CRC-16 校验码
 * @param data  数据缓冲区指针
 * @param len   数据长度（字节数）
 * @return      16位 CRC 值（小端序存储时，低字节在前）
 * 
 * @note 多项式: 0x8005
 * @note 初始值: 0xFFFF
 * @note 无异或输出
 */
uint16_t Crc16Modbus(const uint8_t *data, uint16_t len);

/**
 * @brief 验证 Modbus CRC-16（包含帧中的 CRC）
 * @param data  完整帧数据（含 CRC 两字节）
 * @param len   总长度（含 CRC）
 * @return      true=CRC正确, false=CRC错误
 * @note        内部按"低字节在前"从 data[len-2]、data[len-1] 取帧内 CRC 比对
 */
bool Crc16Verify(const uint8_t *data, uint16_t len);


#endif
