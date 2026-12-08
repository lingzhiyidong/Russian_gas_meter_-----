#include "i2c_har.h"
#include "gpio.h"

/*==================== 硬件引脚配置 ====================*/
#define I2C_SLAVEADDR     0xA0    /* BL24CM1A 基地址 */

#define SDA_PORT          GpioPortB
#define SDA_PIN           GpioPin8

#define SCL_PORT          GpioPortB
#define SCL_PIN           GpioPin9

#define WP_PORT           GpioPortC
#define WP_PIN            GpioPin1

#define EEPROM_ADDR_MAX   0x20000  /* 128KB: 0x0000~0x1FFFF */
#define EEPROM_PAGE_SIZE  256

/*==================== WP 写保护控制 ====================
 * writable=TRUE  → WP=0 允许写入
 * writable=FALSE → WP=1 写保护
 *---------------------------------*/
static void EEPROM_WP_Set(bool writable)
{
    stc_gpio_cfg_t cfg;
    DDL_ZERO_STRUCT(cfg);
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    cfg.enDir = GpioDirOut;
    cfg.enOD  = GpioOdDisable;
    cfg.enPu  = GpioPuDisable;
    cfg.enPd  = GpioPdDisable;
    Gpio_Init(WP_PORT, WP_PIN, &cfg);

    if (writable)
        Gpio_ClrIO(WP_PORT, WP_PIN);   /* WP=0 允许写 */
    else
        Gpio_SetIO(WP_PORT, WP_PIN);   /* WP=1 写保护 */
}

/*==================== I2C 延时 (~10us) ====================*/
static void I2C_Delay(void)
{
    delay10us(1);
}

/*==================== 初始化 GPIO ====================*/
void Soft_I2C_Init(void)
{
    stc_gpio_cfg_t c;
    DDL_ZERO_STRUCT(c);

    /* I2C 开漏输出 + 上拉 */
    c.enDir = GpioDirOut;
    c.enOD  = GpioOdEnable;
    c.enPu  = GpioPuEnable;
    c.enPd  = GpioPdDisable;

    Gpio_Init(SDA_PORT, SDA_PIN, &c);
    Gpio_Init(SCL_PORT, SCL_PIN, &c);

    /* 空闲状态：总线高电平 */
    Gpio_SetIO(SDA_PORT, SDA_PIN);
    Gpio_SetIO(SCL_PORT, SCL_PIN);

    EEPROM_WP_Set(FALSE);   /* 上电默认写保护 */
}

/*==================== I2C Start ====================*/
static void Soft_I2C_Start(void)
{
    Gpio_SetIO(SDA_PORT, SDA_PIN);
    Gpio_SetIO(SCL_PORT, SCL_PIN);
    I2C_Delay();
    Gpio_ClrIO(SDA_PORT, SDA_PIN);
    I2C_Delay();
    Gpio_ClrIO(SCL_PORT, SCL_PIN);
}

/*==================== I2C Stop ====================*/
static void Soft_I2C_Stop(void)
{
    Gpio_ClrIO(SDA_PORT, SDA_PIN);
    I2C_Delay();
    Gpio_SetIO(SCL_PORT, SCL_PIN);
    I2C_Delay();
    Gpio_SetIO(SDA_PORT, SDA_PIN);
    I2C_Delay();
}

/*==================== 写一字节，返回ACK ====================*/
static uint8_t Soft_I2C_WriteByte(uint8_t dat)
{
    for (uint8_t i = 0; i < 8; i++) {
        if (dat & 0x80)
            Gpio_SetIO(SDA_PORT, SDA_PIN);
        else
            Gpio_ClrIO(SDA_PORT, SDA_PIN);
        dat <<= 1;
        I2C_Delay();
        Gpio_SetIO(SCL_PORT, SCL_PIN);
        I2C_Delay();
        Gpio_ClrIO(SCL_PORT, SCL_PIN);
    }

    /* 读取 ACK */
    Gpio_SetIO(SDA_PORT, SDA_PIN);
    I2C_Delay();
    Gpio_SetIO(SCL_PORT, SCL_PIN);
    I2C_Delay();
    uint8_t ack = Gpio_GetInputIO(SDA_PORT, SDA_PIN);
    Gpio_ClrIO(SCL_PORT, SCL_PIN);
    return ack;   /* 0=ACK, 1=NACK */
}

/*==================== 读一字节 ====================*/
static uint8_t Soft_I2C_ReadByte(uint8_t ack)
{
    uint8_t dat = 0;
    Gpio_SetIO(SDA_PORT, SDA_PIN);

    for (uint8_t i = 0; i < 8; i++) {
        dat <<= 1;
        Gpio_SetIO(SCL_PORT, SCL_PIN);
        I2C_Delay();
        if (Gpio_GetInputIO(SDA_PORT, SDA_PIN))
            dat |= 1;
        Gpio_ClrIO(SCL_PORT, SCL_PIN);
        I2C_Delay();
    }

    /* 发送 ACK/NACK */
    if (ack)
        Gpio_ClrIO(SDA_PORT, SDA_PIN);   /* ACK=0 */
    else
        Gpio_SetIO(SDA_PORT, SDA_PIN);   /* NACK=1 */
    I2C_Delay();
    Gpio_SetIO(SCL_PORT, SCL_PIN);
    I2C_Delay();
    Gpio_ClrIO(SCL_PORT, SCL_PIN);
    Gpio_SetIO(SDA_PORT, SDA_PIN);
    return dat;
}

/*==================== 发送设备地址+16位地址，检查ACK ====================*/
static bool EEPROM_SendAddr(uint32_t addr)
{
    uint8_t dev = I2C_SLAVEADDR | ((addr >> 16) & 0x01);

    if (Soft_I2C_WriteByte(dev) != 0)
        return false;
    if (Soft_I2C_WriteByte((addr >> 8) & 0xFF) != 0)
        return false;
    if (Soft_I2C_WriteByte(addr & 0xFF) != 0)
        return false;
    return true;
}

/*==================== ACK 轮询等待写入完成 ====================
 * 页写周期内 EEPROM 不响应ACK，轮询直到响应或超时
 * 超时返回 FALSE
 *---------------------------------*/
static bool EEPROM_WaitWriteDone(uint32_t addr, uint16_t timeout_ms)
{
    uint8_t dev = I2C_SLAVEADDR | ((addr >> 16) & 0x01);
    for (uint16_t t = 0; t < timeout_ms; t++) {
        Soft_I2C_Start();
        if (Soft_I2C_WriteByte(dev) == 0) {
            Soft_I2C_Stop();
            return true;    /* 收到ACK，写入完成 */
        }
        Soft_I2C_Stop();
        delay1ms(1);
    }
    return false;   /* 超时 */
}

/*==================== BL24CM1A 写 N 字节（自动分页） ====================*/
bool EEPROM_Write(uint32_t addr, uint8_t *buf, uint16_t len)
{
    if (addr >= EEPROM_ADDR_MAX || buf == NULL || len == 0)
        return false;

    EEPROM_WP_Set(TRUE);    /* WP=0 允许写入 */

    uint32_t curr = addr;
    while (len > 0) {
        uint16_t page_offset = curr & (EEPROM_PAGE_SIZE - 1);
        uint16_t wlen = EEPROM_PAGE_SIZE - page_offset;
        if (wlen > len) wlen = len;

        Soft_I2C_Start();
        if (!EEPROM_SendAddr(curr)) {
            Soft_I2C_Stop();
            EEPROM_WP_Set(FALSE);
            return false;
        }

        for (uint16_t i = 0; i < wlen; i++) {
            if (Soft_I2C_WriteByte(buf[i]) != 0) {
                Soft_I2C_Stop();
                EEPROM_WP_Set(FALSE);
                return false;
            }
        }
        Soft_I2C_Stop();

        /* ACK 轮询等待页写完成，超时10ms */
        if (!EEPROM_WaitWriteDone(curr, 10)) {
            EEPROM_WP_Set(FALSE);
            return false;
        }

        buf  += wlen;
        curr += wlen;
        len  -= wlen;
    }

    EEPROM_WP_Set(FALSE);   /* WP=1 恢复写保护 */
    return true;
}

/*==================== BL24CM1A 读 N 字节 ====================*/
bool EEPROM_Read(uint32_t addr, uint8_t *buf, uint16_t len)
{
    if (addr >= EEPROM_ADDR_MAX || buf == NULL || len == 0)
        return false;

    /* 伪随机读：先发地址，再重复起始后切换读模式 */
    Soft_I2C_Start();
    if (!EEPROM_SendAddr(addr)) {
        Soft_I2C_Stop();
        return false;
    }

    Soft_I2C_Start();   /* Repeated Start */
    uint8_t dev_r = I2C_SLAVEADDR | ((addr >> 16) & 0x01) | 0x01;
    if (Soft_I2C_WriteByte(dev_r) != 0) {
        Soft_I2C_Stop();
        return false;
    }

    for (uint16_t i = 0; i < len; i++) {
        buf[i] = Soft_I2C_ReadByte(i < len - 1 ? 1 : 0);
        /*                      ACK=1(中间)    NACK=0(末字节) */
    }

    Soft_I2C_Stop();
    return true;
}