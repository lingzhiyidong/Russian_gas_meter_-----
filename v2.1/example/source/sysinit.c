#include "sysinit.h"
#include "sys_run.h"
#include "sq_board_har.h"
#include "time_har.h"
#include "lcd_har.h"
#include "key_har.h"
#include "wdt.h"
#include "gpio.h"
#include "flash.h"
#include "cap_har.h"
#include "host_pc_har.h"
#include "eep_server.h"
#include "lcd_server.h"
#include "i2c_har.h"
#include "net_har.h"
#include "rcr16_util.h"
#include "lpm.h"
#include "RS485_driver.h"

void App_SystemClkInit_RCH(en_sysctrl_rch_freq_t enRchFreq)
{  
    ///< RCH时钟不同频率的切换，需要先将时钟切换到RCL
    Sysctrl_SetRCLTrim(SysctrlRclFreq38400);
    Sysctrl_SetRCLStableTime(SysctrlRclStableCycle64);
    Sysctrl_ClkSourceEnable(SysctrlClkRCL, TRUE);
    Sysctrl_SysClkSwitch(SysctrlClkRCL);
    
    ///< 加载目标频率的RCH的TRIM值
    Sysctrl_SetRCHTrim(enRchFreq);
    ///< 使能RCH
    Sysctrl_ClkSourceEnable(SysctrlClkRCH, TRUE);
    ///< 时钟切换到RCH
    Sysctrl_SysClkSwitch(SysctrlClkRCH);
    ///< HCLK不超过24M：此处设置FLASH读等待周期为0 cycle
    Flash_WaitCycle(FlashWaitCycle0);
    delay1ms(50);
}

void SysClk_To_RCL_RCH(void)
{ 
	Sysctrl_SetPeripheralGate(SysctrlPeripheralFlash, TRUE);
	Flash_WaitCycle(FlashWaitCycle0);
    Sysctrl_XTLDriverCfg(SysctrlXtlAmp1, SysctrlXtalDriver1);
    Sysctrl_ClkSourceEnable(SysctrlClkXTL, TRUE);
	delay1ms(50);
    ///< 加载目标频率的RCH的TRIM值
	App_SystemClkInit_RCH(SysctrlRchFreq8MHz);
	App_SystemClkInit_RCH(SysctrlRchFreq16MHz);
//
}

void GPIO_Set_ALL_AIN_Close_GPIO_Clock(void)
{
    // 开 GPIO 时钟仅用于配置
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);
    // SWD 彻底断电
    Sysctrl_SetFunc(SysctrlSWDUseIOEn, TRUE);
	  Sysctrl_SetPeripheralGate(SysctrlPeripheralSwd, FALSE);
    // 所有 GPIO = 模拟输入 AIN
    M0P_GPIO->PAADS = 0xFFFF;
    M0P_GPIO->PBADS = 0xFFFF;
    M0P_GPIO->PCADS = 0xFFFF;
    M0P_GPIO->PDADS = 0xFFFF;
    M0P_GPIO->PEADS = 0xFFFF;
    M0P_GPIO->PFADS = 0xFFFF;
    // 关 GPIO 时钟

}
static void App_WdtInit(void)
{
    ///< 开启WDT外设时钟
    Sysctrl_SetPeripheralGate(SysctrlPeripheralWdt,TRUE);
    ///< WDT 初始化
    Wdt_Init(WdtResetEn, WdtT6s55);
		Wdt_Start();
}

/* 只算前 0xFFE0 字节，最后32字节不参与校验 */
/* AC6正确语法：放在Flash 0xFFF0处 */


#define FLASH_CODE_START  0x00000000U
#define CRC_CHECK_LEN     0xFFE0U

static uint16_t Crc16Modbus_Bitwise(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;
    while (len--) {
        crc ^= *data++;
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 1)
                crc = (crc >> 1) ^ 0xA001;
            else
                crc >>= 1;
        }
    }
    return crc;
}



void Firmware_CrcInit(void)
{
#ifdef DEBUG_CLEAR_CRC_MARK
    {
        uint8_t zero[2] = {0, 0};
        EEPROM_Write(MOD_CRC_ADDR_BZ, zero, 2);
    }
    return;
#endif
    uint8_t flag = 0;

    if (!getTxCrc()) {
        uint16_t crc = Crc16Modbus_Bitwise((uint8_t *)FLASH_CODE_START, CRC_CHECK_LEN);
				Eeprom_Tx_CRC16(crc);
    }
}

bool Firmware_CrcCheck(void)
{
    uint16_t crc = Crc16Modbus_Bitwise((uint8_t *)FLASH_CODE_START, CRC_CHECK_LEN);
		g_dev_info.CRC16=Eeprom_Rx_CRC();
    return (crc == g_dev_info.CRC16);
}

void userSys_Init(void)
{
	GPIO_Set_ALL_AIN_Close_GPIO_Clock();
	SysClk_To_RCL_RCH();
	
	Umu_LpUartCfg(); //流道串口初始化
	callbackInit();//运行回调初始化
	drv_RtcCfg();//RTC初始化
	drv_LPTimer0Init();//定时器初始化
	LcdGlassCfg();
	Soft_I2C_Init();
	Uart1_Cfg();

	App_UserKeyInit();//按键初始化
	uint8_t tempEEp = EEPROM_ReadParam();
	if(tempEEp>0) lcd_prod_test(tempEEp);

	Firmware_CrcInit();
	App_WdtInit();
	cap_har_init();
#ifndef DEBUG_SKIP_CRC
    /* 调试/台架构建跳过固件完整性校验：新编译的固件字节必然与 EEPROM 里
     * 登记的 CRC 不同，不跳过会进入 CrC_Err 复位循环，程序永远到不了主循环。 */
	if (!Firmware_CrcCheck())
	{
			while (1) {
				lcd_prod_test(24);
				Lpm_GotoDeepSleep(true);
			}
	}
#endif /* DEBUG_SKIP_CRC */	
	
}