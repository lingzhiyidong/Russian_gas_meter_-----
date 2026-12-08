#include "sq_board_har.h"
#include "gpio.h"
#include "lpuart.h"

static drv_umu_t drv_umu_cb=NULL;
void drv_umu_register_cb(drv_umu_t cb)
{
	drv_umu_cb = cb;
}

UMU_RxData_t u_rxData_t={
	.har=0,
	.rxDataLen=0,
	.rxLen=0
};

void Umu_LpUartCfg(void)
{
    stc_gpio_cfg_t stcGpioCfg;
    
    DDL_ZERO_STRUCT(stcGpioCfg);
    
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio,TRUE);

     ///<深度休眠模式外部端口配置(STK)
    ///<TX
    stcGpioCfg.enDir =  GpioDirOut;
		stcGpioCfg.enOD = GpioOdEnable;
		stcGpioCfg.enPu  = GpioPuEnable;
    Gpio_Init(GpioPortC,GpioPin10,&stcGpioCfg);
    Gpio_SetAfMode(GpioPortC,GpioPin10,GpioAf1); //配置PA00为LPUART1_TX
		DDL_ZERO_STRUCT(stcGpioCfg);
    //<RX
    stcGpioCfg.enDir =  GpioDirIn;
		stcGpioCfg.bOutputVal = FALSE;
		stcGpioCfg.enPu  = GpioPuEnable;
    Gpio_Init(GpioPortC,GpioPin11,&stcGpioCfg);
    Gpio_SetAfMode(GpioPortC,GpioPin11,GpioAf1); //配置PA01为LPUART1_RX
    stc_lpuart_cfg_t  stcCfg;
    DDL_ZERO_STRUCT(stcCfg); 
		
    ///<外设模块时钟使能
    Sysctrl_SetPeripheralGate(SysctrlPeripheralLpUart1,TRUE);    
    
    ///<LPUART 初始化
    stcCfg.enStopBit = LPUart1bit;                   ///<1停止位    
    stcCfg.stcBaud.enSclkSel = LPUartMskRcl;         ///<传输时钟源
    stcCfg.stcBaud.u32Sclk = 38400;                  ///<RCL时钟频率 38400Hz
    stcCfg.stcBaud.enSclkDiv = LPUartMsk4Or8Div;     ///<采样分频
    stcCfg.stcBaud.u32Baud = 9600;                   ///<波特率
    stcCfg.enRunMode = LPUartMskMode1;               ///<工作模式
    LPUart_Init(M0P_LPUART1, &stcCfg);
    
    ///<LPUART 中断使能
    LPUart_ClrStatus(M0P_LPUART1,LPUartRC);          ///<清接收中断请求
    LPUart_ClrStatus(M0P_LPUART1,LPUartTC);          ///<清发送中断请求

		LPUart_DisableIrq(M0P_LPUART1,LPUartTxIrq);///<禁止发送中断
		LPUart_EnableIrq(M0P_LPUART1,LPUartRxIrq); ///<使能接收中断
		EnableNvic(LPUART1_IRQn,IrqLevel0,TRUE);         ///<系统中断使能		
}

void LpUart1_IRQHandler(void)
{
    if(LPUart_GetStatus(M0P_LPUART1, LPUartRC))    ///接收数据
		{
					LPUart_ClrStatus(M0P_LPUART1, LPUartRC);   ///<清接收中断请求
					uint8_t temp = LPUart_ReceiveData(M0P_LPUART1);///读取数据
					if(u_rxData_t.rxLen==0)
					{
						if(temp!=0x02&&temp!=0x68) return;
					}
					if(u_rxData_t.rxLen>=90)
					{
						u_rxData_t.rxLen =0;
					}
					
					u_rxData_t.rxBuf[u_rxData_t.rxLen++] = temp;
					if(u_rxData_t.rxBuf[0]==0x02) //基表数据
					{
						if(u_rxData_t.rxLen>=28)
						{
							u_rxData_t.rxDataLen = u_rxData_t.rxLen;
							u_rxData_t.rxLen =0;
							u_rxData_t.har = u_rxData_t.rxBuf[0];
							if(drv_umu_cb!=NULL)drv_umu_cb();
						}
						
					}else //上位机数据
					{
						if(u_rxData_t.rxLen>1&&u_rxData_t.rxLen>=u_rxData_t.rxBuf[1])
						{
							u_rxData_t.rxDataLen = u_rxData_t.rxLen;
							u_rxData_t.rxLen =0;		
							u_rxData_t.har = u_rxData_t.rxBuf[0];							
							if(drv_umu_cb!=NULL)drv_umu_cb();
						}
					}
		}
}

void Umu_TxData(uint8_t *data,uint8_t len)
{
	if(data==NULL) return;
	for(uint8_t i=0;i<len;i++)
	{
		LPUart_SendData(M0P_LPUART1,data[i]);
	}
}	
	
	
	
	
	
	
	
	
	
	
	
	