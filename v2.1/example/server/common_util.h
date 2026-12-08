#ifndef __COMMON_UTIL_H__
#define __COMMON_UTIL_H__
#include "stdint.h"
#include "stdbool.h"
// 置位
#define MY_SET_BIT(reg, n)  ((reg) |= (1U << (n)))
// 将变量 val 的第 bit 位清零 (置 0)
#define MY_CLR_BIT(val, bit)  ((val) &= ~(1U << (bit)))
// 判断变量 val 的第 bit 位是否为 1
#define MY_CHECK_BIT(val, bit) (((val) & (1U << (bit))) != 0U)

typedef struct {
    uint32_t high;  // 整数部分
    uint32_t low;   // 小数部分
} SplitResult_t;

//温度数据拼接工具（返回值带 +4000 偏移）
uint16_t bytes_to_temperature(const uint8_t *bytes);
SplitResult_t split_u64(const uint64_t num, uint8_t decimal_places);
uint8_t u32tostr(uint32_t num, char* str,uint8_t len);
uint16_t Crc16Table(uint8_t *ptr, uint16_t len);
void aes_ecb_decrypt(const uint8_t *key,uint8_t *data,const uint16_t len);
uint16_t pkcs_pad(uint8_t *data, uint16_t data_len);
void aes_ecb_encrypt(const uint8_t *key,uint8_t *data,const uint16_t len);
void bit_remap(uint16_t *bit_zt1, uint16_t *bit_zt2);
uint32_t BytesToU32_BE(const uint8_t buf[4]);
void U32ToBytes_LE(uint32_t val, uint8_t buf[4]);
uint16_t Temp_Convert_toZs(const uint16_t temp);
void U32ToBytes_BE(uint32_t val, uint8_t buf[4]);
void temp_convert(uint16_t rawTemp, uint8_t *tem);
void uint16_to_version(uint16_t ver, char buf[]);
uint8_t Battery_GetPercent(uint16_t voltage_mv);
bool getUs(uint32_t us);
#endif