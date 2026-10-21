#include "key_har.h"
#include "gpio.h"
#include "time_har.h"

//按钮按键回调
static drv_key_t s_key_cb = NULL;
// 应用层调用，注册回调
void drv_key_register_cb(drv_key_t cb) {
    s_key_cb = cb;
}

//开盖回调
static drv_key_t s_coverDet_cb = NULL;
void drv_coverDet_cb(drv_key_t cb)
{
	s_coverDet_cb = cb;
}
void App_UserKeyInit(void)
{
    stc_gpio_cfg_t stcGpioCfg;
    
    ///< 打开GPIO外设时钟门控
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);
    
    ///< 端口方向配置->输入
    stcGpioCfg.enDir = GpioDirIn;
    ///< 端口驱动能力配置->高驱动能力
    stcGpioCfg.enDrv = GpioDrvH;
    ///< 端口上下拉配置->无
    stcGpioCfg.enPu = GpioPuDisable;
    stcGpioCfg.enPd = GpioPdDisable;
    ///< 端口开漏输出配置->开漏输出关闭GpioPdEnable
    stcGpioCfg.enOD = GpioOdDisable;
    ///< 端口输入/输出值寄存器总线控制模式配置->AHB
    stcGpioCfg.enCtrlMode = GpioAHB;
    ///< GPIO IO USER KEY初始化

    Gpio_Init(GpioPortF, GpioPin7, &stcGpioCfg); 
		Gpio_EnableIrq(GpioPortF, GpioPin7, GpioIrqFalling);


//	//开盖
    Gpio_Init(GpioPortF, GpioPin4, &stcGpioCfg); 
		Gpio_EnableIrq(GpioPortF, GpioPin4, GpioIrqFalling);	

	  EnableNvic(PORTD_F_IRQn, IrqLevel3, TRUE);
}


#include "cap_har.h"
volatile static uint8_t key_flag = 0;
void PortF_IRQHandler(void)
{
			if(TRUE == Gpio_GetIrqStatus(GpioPortF, GpioPin7))
			{
				Gpio_ClearIrq(GpioPortF, GpioPin7);
				rrn_t.key_time=0;
				key_flag=1;
				if(s_key_cb!=NULL) s_key_cb();
//				SWD_PinRemap(2);
			}

			if(TRUE == Gpio_GetIrqStatus(GpioPortF, GpioPin4))
			{
				Gpio_ClearIrq(GpioPortF, GpioPin4);
				if(s_coverDet_cb!=NULL) s_coverDet_cb();
				SWD_PinRemap(2);
			}		
} 

uint8_t getKeyFlag(uint8_t *keyTime)
{
		if(key_flag!=1) return 0;
	*keyTime = rrn_t.key_time;
	if(Gpio_GetInputIO(GpioPortF, GpioPin7)) //高电平松开
	{
		Gpio_ClearIrq(GpioPortF, GpioPin7);
		key_flag=0;
		return 0;
	}
    return 1;
}

//开盖复位检测
bool getCoverDet(void)
{
	if(Gpio_GetInputIO(GpioPortF, GpioPin4)) 
	{
		Gpio_ClearIrq(GpioPortF, GpioPin4);
		return true;
	}
	return false;		
}













