#include "host_pc_har.h"
#include "gpio.h"
#include "uart.h"
#include "common_util.h"
#include "time_har.h"
Upload_t upData={
	.rxDataLen=0,
	.frame_head=0,
	.rxLen=0
};
void RiEn(void){Gpio_SetIO(GpioPortB, GpioPin5);}// 打开接收	
static void RiDn(void){Gpio_ClrIO(GpioPortB, GpioPin5);}// 关闭接收	

static drv_upload_t s_upload_cb = NULL;
void Up_Dev_Init(uint8_t *data,drv_upload_t cb)
{
	if(data == NULL) return;
	upData.rx_data = data;
	s_upload_cb = cb;
	Host_Pc_Init();
}


//表头上位机===================================================
#define SIMUART_TX_GPIO_PORT    GpioPortB
#define SIMUART_TX_GPIO_PIN     GpioPin6

#define SIMUART_RX_GPIO_PORT    GpioPortB
#define SIMUART_RX_GPIO_PIN     GpioPin7
//===============================
// GPIO 操作宏（模拟UART必需）
//===============================

#define RX_READ()           Gpio_GetInputIO(SIMUART_RX_GPIO_PORT, SIMUART_RX_GPIO_PIN)

void Host_Pc_Close(void)
{
	Uart_ClrStatus(M0P_UART0,UartRC);                ///<清接收请求
  Uart_ClrStatus(M0P_UART0,UartTC);                ///<清接收请求
	EnableNvic(UART0_2_IRQn, IrqLevel3, FALSE);//关闭中断
	Sysctrl_SetPeripheralGate(SysctrlPeripheralUart0,FALSE);//关闭时钟
	Uart_DisableIrq(M0P_UART0,UartTxIrq);  
	Uart_DisableIrq(M0P_UART0,UartRxIrq);  
	Gpio_ClrIO(GpioPortB, GpioPin5); // PB05=0 关闭接收
	
// ==================== PB06 (TX) ====================	
	  stc_gpio_cfg_t stcGpioCfg;
    DDL_ZERO_STRUCT(stcGpioCfg);
	stcGpioCfg.enDir       = GpioDirIn;        // 输入（最省电）
	stcGpioCfg.enPu        = GpioPuDisable;    // 关闭上拉
	stcGpioCfg.enPd        = GpioPdDisable;    // 关闭下拉
	stcGpioCfg.enOD        = GpioOdDisable;    // 关闭开漏
	stcGpioCfg.bOutputVal  = FALSE;            // 无效
	Gpio_Init(GpioPortB, GpioPin6, &stcGpioCfg);
	Gpio_SetAfMode(GpioPortB, GpioPin6, GpioAf0);  // 关闭复用 → 最省电	
// ==================== PB07 (RX) ====================	
	stcGpioCfg.enDir       = GpioDirIn;        // 输入（最省电）
	stcGpioCfg.enPu        = GpioPuDisable;    // 关闭上拉
	stcGpioCfg.enPd        = GpioPdDisable;    // 关闭下拉
	stcGpioCfg.enOD        = GpioOdDisable;    // 关闭开漏
	stcGpioCfg.bOutputVal  = FALSE;            // 无效
	Gpio_Init(GpioPortB, GpioPin7, &stcGpioCfg);
		Gpio_DisableIrq(GpioPortB, GpioPin7, GpioIrqFalling);
		EnableNvic(PORTB_IRQn, IrqLevel3, false);
// ==================== PB05 (EN) ====================		
	stcGpioCfg.enDir       = GpioDirIn;        // 输入（最省电）
	stcGpioCfg.enPu        = GpioPuDisable;    // 关闭上拉
	stcGpioCfg.enPd        = GpioPdDisable;    // 关闭下拉
	stcGpioCfg.enOD        = GpioOdDisable;    // 关闭开漏
	stcGpioCfg.bOutputVal  = FALSE;            // 无效
	Gpio_Init(GpioPortB, GpioPin5, &stcGpioCfg);
	Gpio_SetAfMode(GpioPortB, GpioPin5, GpioAf0);  // 关闭复用 → 最省电		
	s_upload_cb = NULL;
}
static void uart0_Open(void);
void Host_Pc_Init(void)
{
    stc_gpio_cfg_t stcGpioCfg;
			//EN
		 DDL_ZERO_STRUCT(stcGpioCfg);
		    ///< 端口方向配置->输出(其它参数与以上（输入）配置参数一致)
    stcGpioCfg.enDir = GpioDirOut;
    ///< 端口上下拉配置->下拉
    stcGpioCfg.enPu = GpioPuEnable;
    stcGpioCfg.enPd = GpioPdDisable;
    Gpio_Init(GpioPortB,GpioPin5, &stcGpioCfg);
    RiEn();
	
    ///<TX
		
    DDL_ZERO_STRUCT(stcGpioCfg);
	
		Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio,TRUE); //使能GPIO模块时钟
    stcGpioCfg.enDir       = GpioDirOut;
    stcGpioCfg.enDrv       = GpioDrvH;
    stcGpioCfg.enPu        = GpioPuDisable;
    stcGpioCfg.enPd        = GpioPdDisable;
    stcGpioCfg.enOD        = GpioOdEnable;
		stcGpioCfg.bOutputVal  = TRUE; 
    Gpio_Init(GpioPortB, GpioPin6, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortB, GpioPin6, GpioAf2);          //配置PA02 端口为URART1_TX
    stc_uart_cfg_t    stcCfg;

    DDL_ZERO_STRUCT(stcCfg);
    
    ///< 开启外设时钟
    Sysctrl_SetPeripheralGate(SysctrlPeripheralUart0,TRUE);///<使能uart1模块时钟
    
    ///<UART Init
    stcCfg.enRunMode        = UartMskMode1;          ///<模式3
    stcCfg.enStopBit        = UartMsk1bit;           ///<1bit停止位
    stcCfg.stcBaud.u32Baud  = 2400;                  ///<波特率9600
    stcCfg.stcBaud.enClkDiv = UartMsk8Or16Div;       ///<通道采样分频配置
    stcCfg.stcBaud.u32Pclk  = Sysctrl_GetPClkFreq(); ///<获得外设时钟（PCLK）频率值
    Uart_Init(M0P_UART0, &stcCfg);                   ///<串口初始化		
    ///<UART中断使能
    Uart_ClrStatus(M0P_UART0,UartRC);                ///<清接收请求
    Uart_ClrStatus(M0P_UART0,UartTC);                ///<清接收请求
    Uart_DisableIrq(M0P_UART0,UartRxIrq);             ///<使能串口接收中断
		Uart_DisableIrq(M0P_UART0,UartTxIrq);             ///<使能串口接收中断    
    EnableNvic(UART0_2_IRQn, IrqLevel3, TRUE);       ///<系统中断使能

    ///<RX
    stcGpioCfg.enDir = GpioDirIn;
		stcGpioCfg.enDrv       = GpioDrvH;
		stcGpioCfg.enPd   = GpioPdDisable;
		stcGpioCfg.enPu  = GpioPuEnable;
		stcGpioCfg.bOutputVal = TRUE;
    ///< 端口开漏输出配置->开漏输出关闭GpioPdEnable
    stcGpioCfg.enOD = GpioOdDisable;
    ///< 端口输入/输出值寄存器总线控制模式配置->AHB
    stcGpioCfg.enCtrlMode = GpioAHB;
    ///< GPIO IO USER KEY初始化
    Gpio_Init(GpioPortB, GpioPin7, &stcGpioCfg);
		Gpio_EnableIrq(GpioPortB, GpioPin7, GpioIrqFalling);
		EnableNvic(PORTB_IRQn, IrqLevel3, TRUE);

}

static void uart0_Open(void)
{
    stc_gpio_cfg_t stcGpioCfg;
    DDL_ZERO_STRUCT(stcGpioCfg);	
	  Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio,TRUE); //使能GPIO模块时钟
    stcGpioCfg.bOutputVal = TRUE;	
    stcGpioCfg.enDir = GpioDirIn;	
    Gpio_Init(GpioPortB, GpioPin7, &stcGpioCfg);	
	Gpio_SetAfMode(GpioPortB, GpioPin7, GpioAf2);
	Uart_EnableIrq(M0P_UART0,UartRxIrq);             ///<使能串口接收中断
}

static void uart0_Close(void)
{
	  Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio,TRUE); //使能GPIO模块时钟	
	Uart_DisableIrq(M0P_UART0,UartRxIrq);             ///关闭串口接收中断
	Gpio_SetAfMode(GpioPortB, GpioPin7, GpioAf0);
    stc_gpio_cfg_t stcGpioCfg;
    DDL_ZERO_STRUCT(stcGpioCfg);	
    stcGpioCfg.enDir = GpioDirIn;
		stcGpioCfg.enPd   = GpioPdDisable;
		stcGpioCfg.enPu  = GpioPuEnable;
		stcGpioCfg.bOutputVal = TRUE;
    ///< 端口开漏输出配置->开漏输出关闭GpioPdEnable
    stcGpioCfg.enOD = GpioOdDisable;
    ///< 端口输入/输出值寄存器总线控制模式配置->AHB
    stcGpioCfg.enCtrlMode = GpioAHB;
    ///< GPIO IO USER KEY初始化
    Gpio_Init(GpioPortB, GpioPin7, &stcGpioCfg);	
	Gpio_EnableIrq(GpioPortB, GpioPin7, GpioIrqFalling);
}


void Host_PcTx(uint8_t *data,uint16_t len)
{	
	for(uint16_t i=0;i<len;i++)
	{
		 Uart_SendDataPoll(M0P_UART0,data[i]);
	}
}

//UART0中断函数
uint8_t u8RxData=0;
void Uart0_IRQHandler(void)
{
    if(Uart_GetStatus(M0P_UART0, UartRC))         //UART1数据接收
    {
        Uart_ClrStatus(M0P_UART0, UartRC);        //清中断状态位
        u8RxData = Uart_ReceiveData(M0P_UART0);   //接收数据字节
				if(upData.rxLen == 0)
				{
					if(u8RxData!=0xA8&&u8RxData!=0x68)
					{
						uart0_Close();
						return;
					}
				}
				if(upData.rxLen>=255) upData.rxLen=0;
				upData.rx_data[upData.rxLen++] = u8RxData;	
				
				if (upData.rx_data[0] == 0xA8)
				{
						if (upData.rxLen > 3 && upData.rxLen >= (uint16_t)(upData.rx_data[2] << 8 | upData.rx_data[1]))
						{
								upData.rxDataLen = upData.rxLen;
								upData.rxLen = 0;
								upData.frame_head = upData.rx_data[0];
								RiDn();
								if (s_upload_cb != NULL) s_upload_cb();
							uart0_Close();
						}
				}
				else if (upData.rx_data[0] == 0x68 && upData.rxLen > 3)
				{
						if (upData.rx_data[2] == 0xE1 && upData.rx_data[3] == 0xA1)
						{
								if (upData.rxLen >= upData.rx_data[1])
								{
										upData.rxDataLen = upData.rxLen;
										upData.rxLen = 0;
										upData.frame_head = 0xAB;
										RiDn();
										if (s_upload_cb != NULL) s_upload_cb();
									uart0_Close();
								}
						}
						else
						{
								if (upData.rxLen >= upData.rx_data[2])
								{
										upData.rxDataLen = upData.rxLen;
										upData.rxLen = 0;
										upData.frame_head = upData.rx_data[0];
										RiDn();
										if (s_upload_cb != NULL) s_upload_cb();
									uart0_Close();
								}
						}
				}			
    }
    
    if(Uart_GetStatus(M0P_UART0, UartTC))         //UART1数据发送
    {
        Uart_ClrStatus(M0P_UART0, UartTC);        //清中断状态位
    }

}

void PortB_IRQHandler(void)
{
    if (TRUE == Gpio_GetIrqStatus(SIMUART_RX_GPIO_PORT, SIMUART_RX_GPIO_PIN))
    {
        Gpio_ClearIrq(SIMUART_RX_GPIO_PORT, SIMUART_RX_GPIO_PIN);
        Gpio_DisableIrq(SIMUART_RX_GPIO_PORT, SIMUART_RX_GPIO_PIN, GpioIrqFalling);
				delay10us(5);
				if(RX_READ())
				{
					Gpio_ClearIrq(SIMUART_RX_GPIO_PORT, SIMUART_RX_GPIO_PIN);
					Gpio_EnableIrq(SIMUART_RX_GPIO_PORT, SIMUART_RX_GPIO_PIN,GpioIrqFalling);
					return ;
				}
				
				delay10us(49);
				uint8_t Rdata =0;

        for (uint8_t rx_bit_cnt = 0; rx_bit_cnt < 8; rx_bit_cnt++)
        {
            Rdata >>= 1;
            if (RX_READ()) Rdata |= 0x80;
            delay10us(42); 
        }

				if(upData.rxLen == 0)upData.frame_head=Rdata;
				if(upData.frame_head==0xA8||upData.frame_head==0x68) upData.rx_data[upData.rxLen++] = Rdata;	
				
    }		
				
				Gpio_ClearIrq(SIMUART_RX_GPIO_PORT, SIMUART_RX_GPIO_PIN);
				Gpio_EnableIrq(SIMUART_RX_GPIO_PORT, SIMUART_RX_GPIO_PIN,GpioIrqFalling);
	
    if (upData.frame_head == 0xA8)
    {
        if (upData.rxLen > 3 && upData.rxLen >= (uint16_t)(upData.rx_data[2] << 8 | upData.rx_data[1]))
        {
            upData.rxDataLen = upData.rxLen;
            upData.rxLen = 0;
            RiDn();
            if (s_upload_cb != NULL) s_upload_cb();
        }
    }
    else if (upData.rx_data[0] == 0x68 && upData.rxLen > 3)
    {
        if (upData.rx_data[2] == 0xE1 && upData.rx_data[3] == 0xA1)
        {
            if (upData.rxLen >= upData.rx_data[1])
            {
                upData.rxDataLen = upData.rxLen;
                upData.rxLen = 0;
                upData.frame_head = 0xAB;
                RiDn();
                if (s_upload_cb != NULL) s_upload_cb();
            }
        }
        else
        {
            if (upData.rxLen >= upData.rx_data[2])
            {
                upData.rxDataLen = upData.rxLen;
                upData.rxLen = 0;
                RiDn();
                if (s_upload_cb != NULL) s_upload_cb();
            }
        }
    }
}

bool irTimeEn(void)
{
	if(rrn_t.iR_time>=4)
	{
		RiEn();
		rrn_t.iR_time=0;
		return false;
	}
	return true;
}
