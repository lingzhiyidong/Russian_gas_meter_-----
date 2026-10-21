#ifndef __COMMON_UTIL_H__
#define __COMMON_UTIL_H__
#include "stdint.h"
#include "stdbool.h"

/* ===========================================================================
 * 文件：common_util.h
 * 作用：全工程通用的工具函数集合 —— 位操作宏、数值拆分、字符串转换、
 *       CRC16 查表、AES 加解密、字节序转换、温度换算、电量百分比等。
 * =========================================================================*/

// 置位
/* 把变量 reg 的第 n 位置 1（reg |= 1<<n） */
#define MY_SET_BIT(reg, n)  ((reg) |= (1U << (n)))
// 将变量 val 的第 bit 位清零 (置 0)
/* 把变量 val 的第 bit 位清 0（val &= ~(1<<bit)） */
#define MY_CLR_BIT(val, bit)  ((val) &= ~(1U << (bit)))
// 判断变量 val 的第 bit 位是否为 1
/* 判断变量 val 的第 bit 位是否为 1，返回 true/false */
#define MY_CHECK_BIT(val, bit) (((val) & (1U << (bit))) != 0U)

/* 64 位整数拆分结果：拆成"整数部分"和"小数部分" */
typedef struct {
    uint32_t high;  // 整数部分
    uint32_t low;   // 小数部分
} SplitResult_t;

//温度数据拼接工具（返回值带 +4000 偏移）
/* 把基表帧里的 2 字节温度拼成 uint16（大端，最高位为符号位），
 * 返回值带 +4000 偏移，即 4000 表示 0.00℃ */
uint16_t bytes_to_temperature(const uint8_t *bytes);
/* 把一个 64 位累积量按指定小数位数拆成两部分（用于 LCD 显示整数 + 小数）
 * num            : 待拆分的 64 位数值
 * decimal_places : 保留的小数位数（对应 10 的几次方）
 * 返回 高/低 两部分，注意不是四舍五入而是直接截断 */
SplitResult_t split_u64(const uint64_t num, uint8_t decimal_places);
/* 32 位无符号整数转字符串，不足 len 位时左侧补 '0'
 * num : 待转换的数值
 * str : 输出缓冲
 * len : 固定位数（例如 3 → "007"；num==0 时输出 len 个 '0'）
 * 返回 实际写入的字符数（= len） */
uint8_t u32tostr(uint32_t num, char* str,uint8_t len);
/* 查表法计算 CRC16（Modbus 多项式 0xA001 反射、初值 0xFFFF、结果低字节在前）
 * ptr : 数据缓冲区
 * len : 字节数
 * 用途：上位机/掌机通讯帧校验、每条 EEPROM 记录的 crc16、ADC 值校验等（全工程 53 处调用） */
uint16_t Crc16Table(uint8_t *ptr, uint16_t len);
/* AES-128 ECB 解密（原地解密）
 * key  : 16 字节密钥
 * data : 待解密数据（长度须为 16 的整数倍）
 * len  : 数据字节数 */
void aes_ecb_decrypt(const uint8_t *key,uint8_t *data,const uint16_t len);
/* PKCS#7 填充：把 data 补齐到 16 字节的整数倍
 * data     : 待填充缓冲区（容量需足够）
 * data_len : 原始长度
 * 返回 填充后的总长度 */
uint16_t pkcs_pad(uint8_t *data, uint16_t data_len);
/* AES-128 ECB 加密（原地加密，加密后按 PKCS#7 补位）
 * key  : 16 字节密钥
 * data : 待加密数据
 * len  : 数据字节数 */
void aes_ecb_encrypt(const uint8_t *key,uint8_t *data,const uint16_t len);
/* 状态位重映射：把源寄存器 bit_zt1 的置位按映射表搬到目标寄存器 bit_zt2
 * （用于把基表状态字转换成表内约定的 ZT1_xxx 状态位） */
void bit_remap(uint16_t *bit_zt1, uint16_t *bit_zt2);
/* 4 字节大端转 uint32（buf[0] 为最高字节） */
uint32_t BytesToU32_BE(const uint8_t buf[4]);
/* uint32 转 4 字节小端（buf[0] 为最低字节） */
void U32ToBytes_LE(uint32_t val, uint8_t buf[4]);
/* 温度原始值换算成"标况显示用"的温度值（用于 LCD/上报的温度格式化） */
uint16_t Temp_Convert_toZs(const uint16_t temp);
/* uint32 转 4 字节大端（buf[0] 为最高字节） */
void U32ToBytes_BE(uint32_t val, uint8_t buf[4]);
/* 把基表给的原始温度换算成协议用的温度字节组
 * rawTemp : 原始温度（0.01℃，带符号位）
 * tem     : 输出的温度字节（一般为 2 字节 BCD/有符号格式） */
void temp_convert(uint16_t rawTemp, uint8_t *tem);
/* 把版本号整数值转成字符串（例如 300 → "3.0.0"）
 * ver : 版本号 ×100 的整数
 * buf : 输出缓冲区（建议 >= 8 字节） */
void uint16_to_version(uint16_t ver, char buf[]);
/* 按电压估算剩余电量百分比（用于 LCD 电池图标）
 * voltage_mv : 电池电压，单位 mV
 * 返回 0~100 的百分比 */
uint8_t Battery_GetPercent(uint16_t voltage_mv);
/* 微秒级超时判断：以某个时间基准做"经过了 us 微秒吗"的判断
 * us : 需要等待的微秒数
 * 返回 true=已到时 / 条件满足，false=还没到
 * 用途：让主循环里的某些动作按固定周期执行（如 cmd_errLog 每 500ms 一次） */
bool getUs(uint32_t us);
#endif
