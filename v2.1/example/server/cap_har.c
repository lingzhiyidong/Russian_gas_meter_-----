#include "cap_har.h"
#include "gpio.h"
ADCDATA_TypeDef ADCdata ={0};
void capEn(void) //打开电容充电
{
	Gpio_SetIO(GpioPortA,GpioPin13);
}

void capDn(void) //关闭电容充电
{
	 Gpio_ClrIO(GpioPortA,GpioPin13);
}

void cap_har_init(void)
{
#ifndef DEBUG_KEEP_SWD
    /* 调试构建（定义了 DEBUG_KEEP_SWD）时跳过下面整段：
     *   SWD_PinRemap(1) 会把 PA13/PA14 从 SWD 功能切成普通 IO，
     *   PA13 随后还被配成推挽输出给储能电容充电 —— 两者都会让 SWD 失效，
     *   导致 J-Link / GDB Server 断线。正式构建行为完全不变。 */
	SWD_PinRemap(1);
	Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio,TRUE);  ///< 使能GPIO时钟	
  stc_gpio_cfg_t stcGpioCfg;
	DDL_ZERO_STRUCT(stcGpioCfg);	
    stcGpioCfg.enDir = GpioDirOut;
    ///< 端口上上拉
		stcGpioCfg.bOutputVal = FALSE;
    stcGpioCfg.enPu = GpioPuDisable;
    stcGpioCfg.enPd = GpioPdDisable;
		stcGpioCfg.enOD = GpioOdDisable;
    Gpio_Init(GpioPortA,GpioPin13, &stcGpioCfg);	
	capDn();
#endif /* DEBUG_KEEP_SWD */
}


//SWD转换  1= 引脚复用，2=引脚恢复
void SWD_PinRemap(uint8_t num)
{
	if(num==1)
	{
    // 开 GPIO 时钟仅用于配置
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);
    // SWD 彻底断电
    Sysctrl_SetFunc(SysctrlSWDUseIOEn, TRUE);
	  Sysctrl_SetPeripheralGate(SysctrlPeripheralSwd, FALSE);		
		
	}else
	{
    // 开 GPIO 时钟仅用于配置
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);
		capDn();
		 M0P_GPIO->PAADS |= (1u << 13);

		Sysctrl_SetPeripheralGate(SysctrlPeripheralSwd, TRUE);	
    Sysctrl_SetFunc(SysctrlSWDUseIOEn, FALSE);
		
	}
}


//电压检测=====================================电池电压
#include "adc.h"
#include "vc.h"
#include "bgr.h"
//电池拔电检测
void BatUnplugCheck_Init(void)
{
		ADCdata.adcEn = false;

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);
	    stc_gpio_cfg_t stcGpioCfg;
			DDL_ZERO_STRUCT(stcGpioCfg);
			stcGpioCfg.bOutputVal = TRUE;
			stcGpioCfg.enDir = GpioDirOut;
			stcGpioCfg.enPu   = GpioPuEnable;
			stcGpioCfg.enPd   = GpioPdDisable;
    ///< GPIO IO 端口初始化
    Gpio_Init(GpioPortA,GpioPin1, &stcGpioCfg);
	

	
    Gpio_SetAnalogMode(GpioPortA,GpioPin0);        //PA00 (AIN0)
	
		Gpio_SetAnalogMode(GpioPortC,GpioPin0);        //PA00 (AIN0)

    stc_adc_cfg_t              stcAdcCfg;

    DDL_ZERO_STRUCT(stcAdcCfg);
    Sysctrl_SetPeripheralGate(SysctrlPeripheralAdcBgr, TRUE); 
    Bgr_BgrEnable();        ///< 开启BGR
    ///< ADC 初始化配置
    stcAdcCfg.enAdcMode         = AdcScanMode;              ///<采样模式-扫描
    stcAdcCfg.enAdcClkDiv       = AdcMskClkDiv1;            ///<采样分频-1
    stcAdcCfg.enAdcSampCycleSel = AdcMskSampCycle12Clk;      ///<采样周期数-8
    stcAdcCfg.enAdcRefVolSel    = AdcMskRefVolSelInBgr1p5;      ///<参考电压选择-VCC
    stcAdcCfg.enAdcOpBuf        = AdcMskBufDisable;         ///<OP BUF配置-关
    stcAdcCfg.enInRef           = AdcMskInRefEnable;       ///<内部参考电压使能-关
    stcAdcCfg.enAdcAlign        = AdcAlignRight;            ///<转换结果对齐方式-右
    Adc_Init(&stcAdcCfg);
    stc_adc_jqr_cfg_t          stcAdcJqrCfg;
    DDL_ZERO_STRUCT(stcAdcJqrCfg);
    ///< 插队扫描模式功能及通道配置
    ///< 注意：扫描模式下，当配置转换次数为n时，转换通道的配置范围必须为[JQRCH(0)MUX,JQRCH(n-1)MUX]
		stcAdcJqrCfg.bJqrDmaTrig = FALSE;
    stcAdcJqrCfg.u8JqrCnt    = 4;
		Adc_JqrModeCfg(&stcAdcJqrCfg);
		Adc_CfgJqrChannel(AdcJQRCH0MUX, AdcExInputCH0);
		Adc_CfgJqrChannel(AdcJQRCH1MUX, AdcExInputCH10);
    ///< ADC 中断使能
    Adc_EnableIrq();
		Adc_ClrIrqStatus(AdcMskIrqJqr);
    EnableNvic(ADC_DAC_IRQn, IrqLevel3, TRUE);
    ///< 启动插队扫描采样
    Adc_JQR_Start();
}

void BatUnplugCheck_DeInit(void)
{
    /* 1. 停止 ADC 转换 */
    Adc_JQR_Stop();

    /* 2. 关闭 ADC 中断 */
    Adc_DisableIrq();
    Adc_ClrIrqStatus(AdcMskIrqJqr);

    /* 3. 关闭 NVIC */
    EnableNvic(ADC_DAC_IRQn, IrqLevel3, FALSE);

    /* 5. 关闭 BGR（内部参考电压源）*/
		M0P_ADC->CR0 = 0x0u;   // EN=0, IE=0, 所有配置位全部清零
    Bgr_BgrDisable();

    /* 6. 关闭 ADC/BGR 时钟 */
    Sysctrl_SetPeripheralGate(SysctrlPeripheralAdcBgr, FALSE);

    /* 7. 恢复 GPIO 为默认状态 */
    Gpio_SetAnalogMode(GpioPortA, GpioPin0);  // PA0 恢复模拟模式（或改回默认）
    Gpio_SetAnalogMode(GpioPortC, GpioPin0);  // PC0 恢复模拟模式

    /* PA1 恢复为默认数字输入模式 */
    stc_gpio_cfg_t stcGpioCfg;
    DDL_ZERO_STRUCT(stcGpioCfg);
    stcGpioCfg.enDir = GpioDirIn;
    stcGpioCfg.enPu  = GpioPuDisable;
    stcGpioCfg.enPd  = GpioPdDisable;
    Gpio_Init(GpioPortA, GpioPin1, &stcGpioCfg);
		M0P_GPIO->PAADS |= ((1u << 0) | (1u << 1));
		M0P_GPIO->PCADS |= ((1u << 0) | (1u << 1));
}


#define VBAT_K  14851U   // 校准值
#define VBAT_C  14851U   // 校准值

//c原始值：0x832 / 比较值1716
void Adc_IRQHandler(void)
{    
    if(TRUE == Adc_GetIrqStatus(AdcMskIrqJqr))
    {
       Adc_ClrIrqStatus(AdcMskIrqJqr);
			 ADCdata.ADC_value_K=  (uint32_t)Adc_GetJqrResult(AdcJQRCH0MUX)* VBAT_K >> 16;  //获取顺序扫描通道1
       ADCdata.ADC_value_C=  (uint32_t)Adc_GetJqrResult(AdcJQRCH1MUX);  //获取顺序扫描通道1	
			 ADCdata.adcEn = true;			
			 BatUnplugCheck_DeInit();			
    }
}























