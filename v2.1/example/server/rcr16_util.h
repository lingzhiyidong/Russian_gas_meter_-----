#ifndef __RCR16_UTIL_H__
#define __RCR16_UTIL_H__
#include "stdint.h"
#include "stdbool.h"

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
 */
bool Crc16Verify(const uint8_t *data, uint16_t len);






#endif