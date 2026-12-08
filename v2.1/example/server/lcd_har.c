#include "lcd_har.h"
#include "gpio.h"
#include "lcd.h"


#define BITMAPMASK      0xFF
#define BITMAPDPMASK    0xFE
#define LCDPageNum      21

Display_TypeDef DisplayRAM[4] ={
	{0},{0},{0},{0}
};
uint32_t UnDisplayRAM[4] ={0,0,0,0};

//初始化外部GPIO引脚
void App_lcdGpio(void)
{
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio,TRUE);  ///< 开启GPIO时钟
	
    Gpio_SetAnalogMode(GpioPortA, GpioPin9);  
    Gpio_SetAnalogMode(GpioPortA, GpioPin10); 
    Gpio_SetAnalogMode(GpioPortA, GpioPin11); 
    Gpio_SetAnalogMode(GpioPortA, GpioPin12);   

    Gpio_SetAnalogMode(GpioPortA, GpioPin8);  
    Gpio_SetAnalogMode(GpioPortA, GpioPin9);  
    Gpio_SetAnalogMode(GpioPortC, GpioPin8);  
    Gpio_SetAnalogMode(GpioPortC, GpioPin7);  
    Gpio_SetAnalogMode(GpioPortC, GpioPin6);  
    Gpio_SetAnalogMode(GpioPortB, GpioPin15); 
    Gpio_SetAnalogMode(GpioPortB, GpioPin14); 
    Gpio_SetAnalogMode(GpioPortB, GpioPin13); 
		Gpio_SetAnalogMode(GpioPortB, GpioPin12); 
		Gpio_SetAnalogMode(GpioPortB, GpioPin2); 
		Gpio_SetAnalogMode(GpioPortB, GpioPin1); 
		Gpio_SetAnalogMode(GpioPortB, GpioPin0);
		Gpio_SetAnalogMode(GpioPortC, GpioPin5);
		Gpio_SetAnalogMode(GpioPortC, GpioPin4); 
		Gpio_SetAnalogMode(GpioPortA, GpioPin7); 
		Gpio_SetAnalogMode(GpioPortA, GpioPin6);
		Gpio_SetAnalogMode(GpioPortA, GpioPin5); 
		Gpio_SetAnalogMode(GpioPortA, GpioPin4); 
		Gpio_SetAnalogMode(GpioPortA, GpioPin3); 
		Gpio_SetAnalogMode(GpioPortA, GpioPin2); 
		Gpio_SetAnalogMode(GpioPortC, GpioPin3); 
		Gpio_SetAnalogMode(GpioPortC, GpioPin2);    
}
/*****************************************************************************
*** HC32L136 LCD外设初始化配置函数
*** Name：LCD_GLASS_Init
****************************************************************************/
void LcdGlassCfg(void)
{
	App_lcdGpio();
    Sysctrl_SetPeripheralGate(SysctrlPeripheralLcd,TRUE);   ///< 开启LCD时钟
    stc_lcd_cfg_t stcLCDcfg;
    stc_lcd_segcom_t	LcdSegCom;

    LcdSegCom.u32Seg0_31 =0xFCC00600;
    LcdSegCom.stc_seg32_51_com0_8_t.seg32_51_com0_8=0xffffffff;
    LcdSegCom.stc_seg32_51_com0_8_t.segcom_bit.Com0_3=0;
    Lcd_SetSegCom(&LcdSegCom);                                      ///< LCD COMSEG端口配置

    stcLCDcfg.LcdBiasSrc =	LcdInResMidPower ; //内部电阻分压
    stcLCDcfg.LcdDuty    = LcdDuty4;
    stcLCDcfg.LcdBias		 = LcdBias3;
    stcLCDcfg.LcdCpClk	 = LcdClk2k;
    stcLCDcfg.LcdScanClk = LcdClk128hz;
    stcLCDcfg.LcdMode 	 = LcdMode1;                              ///< 选择模式1
    stcLCDcfg.LcdClkSrc  = LcdRCL;                              ///< LCD时钟选择RCL
    stcLCDcfg.LcdEn      = LcdEnable;                             ///< 使能LCD模块

    Lcd_Init(&stcLCDcfg);


    Lcd_ClearDisp();             ///< 清屏

//	Lcd_FullDisp();
//0 1 2 3 4 5 6 7 8 11 12 13 14 15 16 17 18 19 20 21 24 25
}



/*****************************************************************************
/LCD中8个数码管对应的com口，与两种类型DigitType0（中间不带：）
****************************************************************************/
const Digit_TypeDef DigitInfo[] =
{
    {1, DigitType0},  //Digit--1    seg1{Shift Bits, Mapping Table Select}（数字，对应数码管起始的位置（（8个数码管））
    {3, DigitType0},  //Digit--2    seg3......
    {5, DigitType1},  //Digit--3    seg5......
    {7, DigitType0},  //Digit--4    seg7
    {9, DigitType0},  //Digit--5    ......
    {11, DigitType1}, //Digit--6
    {13, DigitType0}, //Digit--7
    {15, DigitType0}, //Digit--8
};

/*****************************************************************************
/LCD中页面中映射显示的英文字符com口与SEG端口的关系
****************************************************************************/
const LCDPageMAP_TypeDef PageInfo[] =
{
    {2, 0},  //LCDPage_STANDARD_TOTAL      "Total"  {COM, Shift Bits}（显示器页面中对应的英文字符com口与SEG端口的关系）
    {3, 0},  //LCDPage_FLOW_RATE           "FLOW" ......
    {1, 0},  //LCDPage_OPERATING_TOTAL     "Oper" ......
    {3, 17}, //LCDPage_TEMPERATURE 				 "Temp"
    {2, 17}, //LCDPage_PRESSURE						 "Press"
    {0, 1},  //LCDPage_METERID						 "ID"
    {1, 21}  //LCDPage_TIME								 "Time"
};
/*****************************************************************************
/LCD中页面中点（.）信息，对应的SEG端口
****************************************************************************/
const PointInfo_TypeDef PointInfo[] =
{
    {POINT_OFF, 0},//没有点的地方，赋值为0关闭点显示
    {POINT_ON, 3},//第一点
    {POINT_OFF, 0},//间隔一个没有点的数码管，占位
    {POINT_ON, 9},//第2点
    {POINT_ON, 7},//第3点
    {POINT_ON, 13},//第4点
    {POINT_ON, 15},//第5点
    {POINT_OFF, 0}
};//末尾没有点的数码管，占位
/*****************************************************************************
/LCD中com与SEG映射表中英文字符关系
**22位SEG+（高位）10reserved组成32位值
**0x00000003；对应COM1 这一行REmain,ID,被设置为1
****************************************************************************/
const uint32_t LCD_PAGE_MAP_MASK[] =                    //对应页面的open，close
{0x00000003, 0x00300001, 0x00020001, 0x00020001};

/********************************************************
//com0没有lcduint
//com1第19位，0x00080000
//com2第19-20位，0x00180000，/h,℃
//com2第19-20位，0x00180000，m3,￥
*********************************************************/
const uint32_t LCD_UNIT_MAP_MASK[] =
{0x00000000, 0x00080000, 0x00180000, 0x00180000};

/** @brief LETTERS AND NUMBERS MAPPING DEFINITION
  * Table Created by Haixi Code Generator
  * Mapping Relationship
  *--------------------------------------------------------------
  *     A   |    B   |   C   |   D   |   E   |   F   |   G   |   
  *--------------------------------------------------------------
  *     7   |    6   |   5   |   4   |   3   |   2   |   1   |    
  *--------------------------------------------------------------
	*	*/

/*==================================================================================================*/
const Bitmap_TypeDef BitmapType0Tbl[DECODE_TAB_NUM] =
{
    {' ', 0x00}, //Manually Adde //1
    {'0', 0b1111110},	    //2
    {'1', 0b0110000},//3
    {'2', 0b1101101},//4
    {'3', 0b1111001},//5
    {'4', 0b0110011},//6
    {'5', 0b1011011},//7
    {'6', 0b1011111},//8
    {'7', 0b1110000},//9
    {'8', 0b1111111},//10
    {'9', 0b1111011},//11
    {'-', 0b0000001},//12
    {'_', 0b0001000},//13
    {'E', 0b1001111},//14
    {'r', 0b0000101},//15
		{'G', 0b1011110},//16
		{'N', 0b1110110},//17
		{'O', 0b1111110},//18
		{'T', 0b1000110},//19
		{'n', 0b0010101},//20
		{'F', 0b1000111},//21
		{'L', 0b0001110},//22
		{'d', 0b0111101},//23
		{'P', 0b1100111},//24
		{'A', 0b1110111},//25
		{'S', 0b1011011},//26
		{'U', 0b0111110},//27
		{'C', 0b1001110},//28
		{'R', 0b1110111},//29
		{'o', 0b0011101},//30
		{'b', 0b0011111},//31
		{'B', 0b0011111},//32
		{'D', 0b0111101},//33
    //End of Generation
};
void RegAddrRead(uint8_t *regData,uint8_t addr)
{
	for(uint8_t i=0;i<7;i++)
	{
		regData[i] = addr & (1 << i)? 1:0;
	}
}
void RegWrite(char *value,uint8_t len)
{
	if (len > 8) return;

    uint8_t dataR[7]; // 段码数据
    uint8_t addr = 0;

    // 清空显示缓存
    UnDisplayRAM[0] = 0;
    UnDisplayRAM[1] = 0;
    UnDisplayRAM[2] = 0;
    UnDisplayRAM[3] = 0;

    // 基准偏移量：靠右显示，第一个字符显示在 (7 - len + 1) 的位置
    for (uint8_t i = 0; i < len; i++)
    {
        // 计算当前字符应显示在第几个显示位（0~7），实现靠右对齐
        uint8_t display_pos = (8 - len) + i; // 靠右显示起始位置 + 当前字符偏移

        // 查找字符映射
        for (uint8_t j = 0; j < DECODE_TAB_NUM; j++)
        {
            if (value[i] == BitmapType0Tbl[j].Character)
            {
                addr = BitmapType0Tbl[j].Mapping;
                break;
            }
        }

        RegAddrRead(dataR, addr);
        if (display_pos == 2 || display_pos == 5) // 处理带冒号的情况
        {
            UnDisplayRAM[0] |= (display_pos == 2) ?
                (dataR[2] << 5 | dataR[3] << 6) :
                (dataR[2] << 11 | dataR[3] << 12);
            UnDisplayRAM[1] |= (display_pos == 2) ?
                (dataR[0] << 5 | dataR[4] << 6) :
                (dataR[0] << 11 | dataR[4] << 12);
            UnDisplayRAM[2] |= (display_pos == 2) ?
                (dataR[1] << 5 | dataR[5] << 6) :
                (dataR[1] << 11 | dataR[5] << 12);
            UnDisplayRAM[3] |= (display_pos == 2) ?
                (dataR[6] << 6) :
                (dataR[6] << 12);
        }
        else // 不带冒号
        {
            UnDisplayRAM[0] |= dataR[3] << (display_pos * 2 + 2);
            UnDisplayRAM[1] |= dataR[2] << (display_pos * 2 + 1) | dataR[4] << (display_pos * 2 + 2);
            UnDisplayRAM[2] |= dataR[0] << (display_pos * 2 + 1) | dataR[5] << (display_pos * 2 + 2);
            UnDisplayRAM[3] |= dataR[1] << (display_pos * 2 + 1) | dataR[6] << (display_pos * 2 + 2);
        }
    }
}


/*===========================================================================================================*/

/*****************************************************************************
*** HC32L136 LCD外设清除显示内容函数
*** LCD_GLASS_Clear
****************************************************************************/
void LCD_GLASS_Clear(void)
{
    Lcd_ClearDisp();             ///< 清屏
}

/*-----------------------------------------------------------------------------------------------------------*/
/*****************************************************************************
*** HC32L136 LCD外设全部显示函数
*** LCD_GLASS_Fill
****************************************************************************/
void LCD_GLASS_Fill(void)
{
    Lcd_WriteRam(0,0xffffffff);  ///< 赋值寄存器LCDRAM0

    Lcd_WriteRam(1,0xffffffff);  ///< 赋值寄存器LCDRAM1

    Lcd_WriteRam(2,0xffffffff);  ///< 赋值寄存器LCDRAM2

    Lcd_WriteRam(3,0xffffffff);  ///< 赋值寄存器LCDRAM3

}

/*-----------------------------------------------------------------------------------------------------------*/
/*****************************************************************************
*** HC32L136 LCD外设LCDRAMs数据刷新显示函数
*** LCD_GLASS_DisplayRefresh
****************************************************************************/

void LCD_GLASS_DisplayRefresh(char *value,uint8_t len,BitFie *bitFie)
{
//信号显示
//		bitFie->fhNumRam1 |= 1<< 17;
//		bitFie->fhNumRam1 |= 1<< 19;
//		uint8_t tempDj = commDataPt.devStat.reeiDJ;
//		if(tempDj==0) //强
//		{
//			bitFie->fhNumRam1 |= 1<< 18;
//			bitFie->fhNumRam2 |= 1<< 18;
//			bitFie->fhNumRam3 |= 1<< 18;
//			bitFie->fhNumRam4 |= 1<< 18;
//		}else if(tempDj==1) //中
//		{
//			bitFie->fhNumRam1 |= 1<< 18;
//			bitFie->fhNumRam2 |= 1<< 18;			
//		}
		
	
		RegWrite(value,len);
    DisplayRAM[0].u32 = LCD_Port_LCDRAM(UnDisplayRAM[0] | bitFie->fhNumRam1);//将数据映射到实际的端口寄存器暂存
    DisplayRAM[1].u32 = LCD_Port_LCDRAM(UnDisplayRAM[1] | bitFie->fhNumRam2);//将数据映射到实际的端口寄存器暂存
    DisplayRAM[2].u32 = LCD_Port_LCDRAM(UnDisplayRAM[2] | bitFie->fhNumRam3);//将数据映射到实际的端口寄存器暂存
    DisplayRAM[3].u32 = LCD_Port_LCDRAM(UnDisplayRAM[3] | bitFie->fhNumRam4);//将数据映射到实际的端口寄存器暂存

    for (uint8_t i = 0; i < 4; i++)
    {
        /*Check if it's necessary to refresh dispRAM registers*/
			
            switch (i)
            {
							case 0:
							{
									Lcd_WriteRam(0, DisplayRAM[0].COM1_BitField.LCDRAM0);
									break;
							}
							case 1:
							{
									Lcd_WriteRam(1, DisplayRAM[1].COM2_BitField.LCDRAM1);
									break;
							}
							case 2:
							{
									Lcd_WriteRam(2, DisplayRAM[2].COM3_BitField.LCDRAM2);
									break;
							}
							case 3:
							{
									Lcd_WriteRam(3, DisplayRAM[3].COM4_BitField.LCDRAM3);
									break;
							}
							default:
									break;
            }
    }
}

