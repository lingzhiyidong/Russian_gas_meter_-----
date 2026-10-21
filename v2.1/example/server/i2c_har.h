#ifndef __I2C_HAR_H__
#define __I2C_HAR_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：i2c_har.h
 * 作用：软件模拟 I2C（GPIO 位翻转）驱动外部 EEPROM 的 HAL 接口。
 * 说明：本板没有硬件 I2C 外设可用，用普通 IO + 延时模拟，
 *       挂的是表外那颗 EEPROM（存参数、历史记录、冻结数据、固件 CRC 登记值）。
 * =========================================================================*/

/* 软 I2C 初始化：配置 SCL/SDA 两个引脚并释放总线 */
void Soft_I2C_Init(void);

/* 从 EEPROM 读数据
 * addr : EEPROM 内部字节地址（0 起）
 * buf  : 读出数据存放缓冲区
 * len  : 要读的字节数
 * 返回 true=读写正常  false=器件无应答(ACK 失败) */
bool EEPROM_Read(uint32_t addr, uint8_t *buf, uint16_t len);

/* 向 EEPROM 写数据
 * addr : EEPROM 内部字节地址
 * buf  : 待写数据
 * len  : 字节数
 * 返回 true=写入成功  false=器件无应答 */
bool EEPROM_Write(uint32_t addr, uint8_t *buf, uint16_t len);

/* 软 I2C 初始化（重复声明，与上面第 6 行等价，历史遗留，可忽略） */
void Soft_I2C_Init(void);

#endif
