#include "net_har.h"
#include "uart.h"
#include "gpio.h"
#include "lptim.h"
typedef struct {
	uint8_t *RxData;//接收数据
	uint8_t RxLen;//接收数据长度
	uint8_t uartRxLen; //读取数据长度
	uint8_t head;
}UART1pStruct;

static UART1pStruct UART1p={
	.RxLen=0,
	.uartRxLen= 0,
	.head=0
};
static drv_net_t drv_net = NULL;

static void App_LPTimerInit(void)
{
    stc_lptim_cfg_t    stcLptCfg;
    DDL_ZERO_STRUCT(stcLptCfg);

    ///< 使能LPTIM0 外设时钟

		Sysctrl_SetPeripheralGate(SysctrlPeripheralLpTim1, TRUE);
    stcLptCfg.enGate   = LptimGateLow;
    stcLptCfg.enGatep  = LptimGatePLow;
    stcLptCfg.enTcksel = LptimXtl;

    stcLptCfg.enCt     = LptimTimerFun;         //计数器功能
    stcLptCfg.enMd     = LptimMode2;            //工作模式为模式1：无自动重装载16位计数器/定时器
		stcLptCfg.enPrs    = LptimPrsDiv2;
		stcLptCfg.u16Arr   = 64881;           // 定时 64881 20ms,  64227 50ms

	  Lptim_Init(M0P_LPTIMER1, &stcLptCfg);
    Lptim_ClrItStatus(M0P_LPTIMER1);   //清除中断标志位
    Lptim_ConfIt(M0P_LPTIMER1, TRUE);  //允许LPTIMER中断
    EnableNvic(LPTIM_0_1_IRQn, IrqLevel0, TRUE);
}

//串口配置
void Uart1_Cfg(void)
{
    stc_gpio_cfg_t stcGpioCfg;
    
    DDL_ZERO_STRUCT(stcGpioCfg);
    
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio,TRUE); //使能GPIO模块时钟
    
    ///<TX
    stcGpioCfg.enDir = GpioDirOut;
    Gpio_Init(GpioPortF, GpioPin0, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortF, GpioPin0, GpioAf3);          //配置PA02 端口为URART1_TX
    
    ///<RX
    stcGpioCfg.enDir = GpioDirIn;
    Gpio_Init(GpioPortF, GpioPin1, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortF, GpioPin1, GpioAf3);          //配置PA03 端口为URART1_RX	
	
    stc_uart_cfg_t    stcCfg;

    DDL_ZERO_STRUCT(stcCfg);
    
    ///< 开启外设时钟
    Sysctrl_SetPeripheralGate(SysctrlPeripheralUart1,TRUE);///<使能uart1模块时钟
    
    ///<UART Init
		stcCfg.enMmdorCk = UartMskDataOrAddr;
    stcCfg.enRunMode        = UartMskMode1;          ///<模式3
    stcCfg.enStopBit        = UartMsk1bit;           ///<1bit停止位
    stcCfg.stcBaud.u32Baud  = 115200;                  ///<波特率9600
    stcCfg.stcBaud.enClkDiv = UartMsk8Or16Div;       ///<通道采样分频配置
    stcCfg.stcBaud.u32Pclk  = Sysctrl_GetPClkFreq(); ///<获得外设时钟（PCLK）频率值
    Uart_Init(M0P_UART1, &stcCfg);                   ///<串口初始化
    
    ///<UART中断使能
    Uart_ClrStatus(M0P_UART1,UartRC);                ///<清接收请求
    Uart_ClrStatus(M0P_UART1,UartTC);                ///<清接收请求
    Uart_EnableIrq(M0P_UART1,UartRxIrq);             ///<使能串口接收中断
		Uart_DisableIrq(M0P_UART1,UartTxIrq);
          ///<系统中断使能
	App_LPTimerInit();
	EnableNvic(UART1_3_IRQn, IrqLevel2, TRUE); 
	Lptim_Cmd(M0P_LPTIMER1, false);
}

void LpTim1_IRQHandler(void)
{
    if (TRUE == Lptim_GetItStatus(M0P_LPTIMER1))
    {
        Lptim_ClrItStatus(M0P_LPTIMER1);//清除LPTimer的中断标志位
				Lptim_Cmd(M0P_LPTIMER1, false);
				UART1p.uartRxLen = UART1p.RxLen;
				UART1p.RxLen =0;
				if(drv_net!=NULL) drv_net(UART1p.uartRxLen);
				
    }
}

void Uart1_IRQHandler(void)
{
    if(Uart_GetStatus(M0P_UART1, UartRC))         //UART1数据接收
    {
				
        Uart_ClrStatus(M0P_UART1, UartRC);        //清中断状态位
				Lptim_Cmd(M0P_LPTIMER1, false);
				Lptim_Cmd(M0P_LPTIMER1, true);
				if(UART1p.RxLen>=255)UART1p.RxLen=0;
        if(UART1p.RxData!=NULL)UART1p.RxData[UART1p.RxLen++] = Uart_ReceiveData(M0P_UART1);   //接收数据字节
    }
    
    if(Uart_GetStatus(M0P_UART1, UartTC))         //UART1数据发送
    {
        Uart_ClrStatus(M0P_UART1, UartTC);        //清中断状态位
				
    }
}


void NB_CTLInit(uint8_t *data)
{
		UART1p.RxData = data;
		UART1p.RxLen=0;
    stc_gpio_cfg_t stcGpioCfg;
    ///< 打开GPIO外设时钟门控
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE); 
    
    ///< 端口方向配置->输出(其它参数与以上（输入）配置参数一致)
    stcGpioCfg.enDir = GpioDirOut;
    ///< 端口上下拉配置->下拉
	stcGpioCfg.bOutputVal= FALSE;
    stcGpioCfg.enPu = GpioPuDisable;
    stcGpioCfg.enPd = GpioPdDisable;
    ///< LED关闭
    //Gpio_ClrIO(GpioPortA, GpioPin15);
    
    ///< GPIO IO LED端口初始化
    Gpio_Init(GpioPortA, GpioPin15, &stcGpioCfg);
   Gpio_SetIO(GpioPortA, GpioPin15);
	//Gpio_ClrIO(GpioPortA, GpioPin15);
	delay1ms(200);
	//stcGpioCfg.enOD =GpioOdEnable;
	stcGpioCfg.bOutputVal= TRUE;
    stcGpioCfg.enPu = GpioPuDisable;
    stcGpioCfg.enPd = GpioPdEnable;
	Gpio_Init(GpioPortC, GpioPin12, &stcGpioCfg);

    stcGpioCfg.enPu = GpioPuEnable;
    stcGpioCfg.enPd = GpioPdDisable;
		delay1ms(500);
	Gpio_Init(GpioPortC, GpioPin12, &stcGpioCfg);
}


void ec800Close(void)
{
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE); 
		stc_gpio_cfg_t stcGpioCfg;
    stcGpioCfg.enDir = GpioDirOut;
    ///< 端口上下拉配置->下拉
		stcGpioCfg.bOutputVal= FALSE;
    stcGpioCfg.enPu = GpioPuDisable;
    stcGpioCfg.enPd = GpioPdEnable;
		Gpio_Init(GpioPortA, GpioPin15, &stcGpioCfg);		
    stcGpioCfg.enPu = GpioPuDisable;
    stcGpioCfg.enPd = GpioPdDisable;		
		Gpio_Init(GpioPortC, GpioPin12, &stcGpioCfg);
}

void drv_net_register_cb(drv_net_t cb)
{
	drv_net = cb;
}

void uart1Tx(uint8_t *data,const uint16_t len)
{
	if(data == NULL) return;
	for(uint16_t i=0;i<len;i++)
	{
		Uart_SendDataPoll(M0P_UART1,data[i]);
	}
}