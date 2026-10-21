#include "RS485_driver.h"
#include "gpio.h"
#include "lpuart.h"

//发送使能
void DE_Enable(void)
{
				Gpio_SetIO(GpioPortF, GpioPin5);
        Gpio_SetIO(GpioPortC, GpioPin13);

}
//接收使能
void RE_Enable(void)
{
	
        Gpio_ClrIO(GpioPortC, GpioPin13);
        Gpio_ClrIO(GpioPortF, GpioPin5);
}
//Gpio_SetIO(GpioPortF, GpioPin4);
//Gpio_ClrIO(GpioPortF, GpioPin5);
void closeRe_De(void);
void RE_DE_Init(void)
{
	stc_gpio_cfg_t stcGpioCfg;
		DDL_ZERO_STRUCT(stcGpioCfg);
		    stcGpioCfg.bOutputVal = FALSE;
        stcGpioCfg.enDir = GpioDirOut;
        stcGpioCfg.enDrv = GpioDrvH;
        stcGpioCfg.enPu = GpioPuDisable;
        stcGpioCfg.enPd = GpioPdDisable;
        stcGpioCfg.enOD = GpioOdDisable;
        //stcGpioCfg.enCtrlMode = GpioFastIO;
				Gpio_Init(GpioPortC, GpioPin13, &stcGpioCfg);
				Gpio_Init(GpioPortF, GpioPin5, &stcGpioCfg);
				RE_Enable();	
				//closeRe_De();
}

void closeRe_De(void)
{
		Gpio_ClrIO(GpioPortC, GpioPin13);
		Gpio_SetIO(GpioPortF, GpioPin5);	
}
	
//< LPUART配置 lp0_t.RxData
void App_LpUart0Cfg(void)
{
    stc_gpio_cfg_t stcGpioCfg;
    
    DDL_ZERO_STRUCT(stcGpioCfg);
    
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio,TRUE);

     ///<深度休眠模式外部端口配置(STK)
    ///<TX
    stcGpioCfg.enDir =  GpioDirOut;
		stcGpioCfg.enOD = GpioOdEnable;
		stcGpioCfg.enPu  = GpioPuEnable;
    Gpio_Init(GpioPortB,GpioPin10,&stcGpioCfg);
    Gpio_SetAfMode(GpioPortB,GpioPin10,GpioAf4); //配置PA00为LPUART1_TX
		DDL_ZERO_STRUCT(stcGpioCfg);
    //<RX
    stcGpioCfg.enDir =  GpioDirIn;
		stcGpioCfg.bOutputVal = TRUE;
    Gpio_Init(GpioPortB,GpioPin11,&stcGpioCfg);
    Gpio_SetAfMode(GpioPortB,GpioPin11,GpioAf3); //配置PA01为LPUART1_RX
    stc_lpuart_cfg_t  stcCfg;
    DDL_ZERO_STRUCT(stcCfg); 
		
    ///<外设模块时钟使能
    Sysctrl_SetPeripheralGate(SysctrlPeripheralLpUart0,TRUE);    
    
    ///<LPUART 初始化
    stcCfg.enStopBit = LPUart1bit;                   ///<1停止位    
    stcCfg.stcBaud.enSclkSel = LPUartMskRcl;         ///<传输时钟源
    stcCfg.stcBaud.u32Sclk = 38400;                  ///<RCL时钟频率 38400Hz
    stcCfg.stcBaud.enSclkDiv = LPUartMsk4Or8Div;     ///<采样分频
    stcCfg.stcBaud.u32Baud = 9600;                   ///<波特率
    stcCfg.enRunMode = LPUartMskMode1;               ///<工作模式
    LPUart_Init(M0P_LPUART0, &stcCfg);
		
    ///<LPUART 中断使能
    LPUart_ClrStatus(M0P_LPUART0,LPUartRC);          ///<清接收中断请求
    LPUart_ClrStatus(M0P_LPUART0,LPUartTC);          ///<清发送中断请求
		LPUart_DisableIrq(M0P_LPUART0,LPUartTxIrq);///<禁止发送中断
		LPUart_EnableIrq(M0P_LPUART0,LPUartRxIrq); ///<使能接收中断	
		EnableNvic(LPUART0_IRQn,IrqLevel3,TRUE);         ///<系统中断使能
		RE_DE_Init();

}

//765
struct LPUART0pStruct{
	uint8_t rxBuf[30];
	uint8_t rxLen;
	uint8_t TxBuf[5];	//发送数据指针
	uint8_t TxLen;	//待发送数据长度
	uint8_t TxOpc;	//已发送数据长度
	bool RxEn;

	bool TxEn;
};
struct LPUART0pStruct LPUART0TX={
	.TxLen=0,
	.TxOpc=0,
	.TxEn=false,
	.RxEn =false,
	.rxLen=0,
	.TxBuf={0xE7,0x01,0x00,0xE8,0x18},
};

uint8_t jscs =0;
static bool lp0En = false;
static uint8_t lp0Js =0;
#include "net_har.h"
void LpUart0_IRQHandler(void)
{
			if(LPUart_GetStatus(M0P_LPUART0, LPUartRC)) //接收中断
			{
			
				uint8_t temp = LPUart_ReceiveData(M0P_LPUART0);///读取数据
//				uart1Tx(&temp,1);
					LPUart_ClrStatus(M0P_LPUART0, LPUartRC);   ///<清接收中断请求
//				if(!lp0En)
//				{
//					if(temp==0xFF)
//					{
//						lp0Js++;
//						if(lp0Js==6) lp0En= true; 
//					}else
//					{
//						lp0Js =0;
//						lp0En= false; 
//					}
//					
//					LPUART0TX.rxLen =0;
//				}else
//				{
//					LPUART0TX.rxBuf[LPUART0TX.rxLen++] = temp;
//					if(LPUART0TX.rxLen>=19)
//					{
//						LPUART0TX.RxEn =true;
//						LPUART0TX.rxLen =0;
//						lp0En= false; 
//						lp0Js=0;	
//						jscs++;
//					}
//				}
			}
			
		if(LPUart_GetStatus(M0P_LPUART0, LPUartTC))       ///接收数据中断
    {
        LPUart_ClrStatus(M0P_LPUART0, LPUartTC);      ///<清发送中断请求
//        if(LPUART0TX.TxOpc< LPUART0TX.TxLen)
//				{
//					LPUart_SendDataIt(M0P_LPUART0,LPUART0TX.TxBuf[LPUART0TX.TxOpc]);
//					LPUART0TX.TxOpc++;
//				}else
//				{
//					LPUART0TX.TxEn = true;
//					LPUart_DisableIrq(M0P_LPUART0,LPUartTxIrq);   ///<禁止发送中断
//					RE_Enable();
//				}
    }
}

void rs485Tx(uint8_t *data,uint8_t len)
{
	DE_Enable();	
	LPUart_EnableIrq(M0P_LPUART0,LPUartTxIrq); //发送中断使能
	LPUart_ClrStatus(M0P_LPUART0,LPUartTC);
	LPUART0TX.TxLen =len;
	LPUART0TX.TxOpc =1;
	LPUart_SendDataIt(M0P_LPUART0,LPUART0TX.TxBuf[0]);
}

// 不带进位 8 位累加和
static uint8_t Sum8_NoCarry(uint8_t *buf, uint8_t len)
{
    uint32_t sum = 0xFA;
    for(uint16_t i=0; i<len; i++)
    {
        sum += buf[i];
    }
    return sum & 0xFF;
}

void alarmValveTx(uint8_t valveZt)
{
//	LPUART0TX.TxBuf[2] = valveZt;
//	LPUART0TX.TxBuf[3] = Sum8_NoCarry(LPUART0TX.TxBuf, 3);
	rs485Tx(LPUART0TX.TxBuf,5);
}
//报警关阀:0:无数据，1：有数据无报警需要应答，2：有报警需要应答 3:报警取消

uint8_t alarmCloseValve(void)
{
	if(!LPUART0TX.RxEn) return 0;
	LPUART0TX.RxEn = false;
	//校验
	uint8_t jym = Sum8_NoCarry(LPUART0TX.rxBuf, 17);
	if(jym==LPUART0TX.rxBuf[17])
	{
		uint8_t bjMod = LPUART0TX.rxBuf[7];
		uint8_t bjMod1 = LPUART0TX.rxBuf[8];
		uint8_t bjMod2 = LPUART0TX.rxBuf[11];

		if(bjMod1==0x82||bjMod1==0x85||bjMod2==0x02)
		{
			return 2;
		}
		
		if(bjMod == 0x02)//报警取消
		{
			return 3;
		}
		return 1;
	}
	return 0;
}


























