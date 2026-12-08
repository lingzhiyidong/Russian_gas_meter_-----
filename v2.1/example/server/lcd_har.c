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

    /* 本板 LCD 引脚（依据原理图：左列=芯片 SEG 号，红列=玻璃段号）
     *   芯片 SEG0 =PA8    SEG1 =PC9    SEG2 =PC8    SEG3 =PC7
     *   芯片 SEG4 =PC6    SEG5 =PB15   SEG6 =PB14   SEG7 =PB13
     *   芯片 SEG8 =PB12   SEG11=PB2    SEG12=PB1    SEG13=PB0
     *   芯片 SEG14=PC5    SEG15=PC4    SEG16=PA7    SEG17=PA6
     *   芯片 SEG18=PA5    SEG19=PA4    SEG44~47=PD11~PD8
     *   COM0~COM3 = PA9~PA12
     * 下面把 22 个 SEG 脚 + 4 个 COM 脚全部设为模拟模式。 */
    Gpio_SetAnalogMode(GpioPortA, GpioPin4);
    Gpio_SetAnalogMode(GpioPortA, GpioPin5);
    Gpio_SetAnalogMode(GpioPortA, GpioPin6);
    Gpio_SetAnalogMode(GpioPortA, GpioPin7);
    Gpio_SetAnalogMode(GpioPortA, GpioPin8);
    Gpio_SetAnalogMode(GpioPortA, GpioPin9);
    Gpio_SetAnalogMode(GpioPortA, GpioPin10);
    Gpio_SetAnalogMode(GpioPortA, GpioPin11);
    Gpio_SetAnalogMode(GpioPortA, GpioPin12);

    Gpio_SetAnalogMode(GpioPortB, GpioPin0);
    Gpio_SetAnalogMode(GpioPortB, GpioPin1);
    Gpio_SetAnalogMode(GpioPortB, GpioPin2);
    Gpio_SetAnalogMode(GpioPortB, GpioPin12);
    Gpio_SetAnalogMode(GpioPortB, GpioPin13);
    Gpio_SetAnalogMode(GpioPortB, GpioPin14);
    Gpio_SetAnalogMode(GpioPortB, GpioPin15);

    Gpio_SetAnalogMode(GpioPortC, GpioPin4);
    Gpio_SetAnalogMode(GpioPortC, GpioPin5);
    Gpio_SetAnalogMode(GpioPortC, GpioPin6);
    Gpio_SetAnalogMode(GpioPortC, GpioPin7);
    Gpio_SetAnalogMode(GpioPortC, GpioPin8);
    Gpio_SetAnalogMode(GpioPortC, GpioPin9);

    Gpio_SetAnalogMode(GpioPortD, GpioPin8);
    Gpio_SetAnalogMode(GpioPortD, GpioPin9);
    Gpio_SetAnalogMode(GpioPortD, GpioPin10);
    Gpio_SetAnalogMode(GpioPortD, GpioPin11);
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

    /* POEN0/POEN1 均为低电平有效（某位写 0 = 使能该 SEG/COM 输出）。
     * 本板玻璃只连接物理 SEG0~8、SEG11~19、SEG44~47，共 22 条段线。 */
    LcdSegCom.u32Seg0_31 =0xFFF00600;                            /* 使能 物理SEG0~8、SEG11~19 */
    LcdSegCom.stc_seg32_51_com0_8_t.seg32_51_com0_8 =0xFE1E1FFF; /* 使能 COM0~3 + 物理SEG44~47 */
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
/*==============================================================================
 * 玻璃逻辑段(0~21) -> 芯片物理 SEG 号 映射表
 *------------------------------------------------------------------------------
 * 依据原理图（左列=芯片 SEG 号，红列=玻璃段号）：
 *   玻璃段  0.. 8 -> 芯片 SEG 19,18,17,16,15,14,13,12,11
 *   玻璃段  9..12 -> 芯片 SEG  8, 7, 6, 5
 *   玻璃段 13..16 -> 芯片 SEG 47,46,45,44   (PD8~PD11，位于第二组 RAM)
 *   玻璃段 17..21 -> 芯片 SEG  4, 3, 2, 1, 0
 *
 * 软件内部统一用"逻辑段号"0~21：数码管 p 占逻辑段 2p+1、2p+2（与 RegWrite 位移一致），
 * 图标/单位/冒号也都在 0~21 范围内。下面两个函数把逻辑段换算成物理 SEG 位，
 * 分别落到 POEN0 组(RAM0~3) 和 POEN1 组(RAM8~11)。
 *
 * 注：该实现覆盖了预编译库 HC32L17X.lib 里 lcd_har_bin.o 的同名函数
 *     （库里那份是给旧板用的：0~8->0~8、9~19->11~21、20->24、21->25）。
 *============================================================================*/
static const uint8_t s_lcdSegMap[22] =
{
    19, 18, 17, 16, 15, 14, 13, 12, 11,   /* 逻辑 0..8   */
     8,  7,  6,  5,                       /* 逻辑 9..12  */
    47, 46, 45, 44,                       /* 逻辑 13..16 */
     4,  3,  2,  1,  0                    /* 逻辑 17..21 */
};

/* 低组：物理 SEG0~31 -> 写入 RAM0~RAM3 */
uint32_t LCD_Port_LCDRAM(uint32_t value)
{
    uint32_t out = 0u;
    uint8_t  i;

    for (i = 0u; i < 22u; i++)
    {
        if ((value & (1uL << i)) != 0u)
        {
            if (s_lcdSegMap[i] < 32u)
            {
                out |= (1uL << s_lcdSegMap[i]);
            }
        }
    }
    return out;
}

/* 高组：物理 SEG32~63 -> 写入 RAM(8 + COM) */
uint32_t LCD_Port_LCDRAM_HI(uint32_t value)
{
    uint32_t out = 0u;
    uint8_t  i;

    for (i = 0u; i < 22u; i++)
    {
        if ((value & (1uL << i)) != 0u)
        {
            if (s_lcdSegMap[i] >= 32u)
            {
                out |= (1uL << (uint8_t)(s_lcdSegMap[i] - 32u));
            }
        }
    }
    return out;
}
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
        addr = 0;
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

    /* 逻辑段 -> 物理 SEG 的换算在 LCD_Port_LCDRAM / LCD_Port_LCDRAM_HI 里完成。
     * 必须同时写两组 RAM：
     *   RAM0~RAM3  = COM0~COM3 的物理 SEG0~31
     *   RAM8~RAM11 = COM0~COM3 的物理 SEG32~63
     * 本板有 4 段接在物理 SEG44~47（PD8~PD11），只写低组的话这 4 段永远无数据。 */
    for (uint8_t i = 0u; i < 4u; i++)
    {
        uint32_t logical;

        switch (i)
        {
            case 0u:  logical = UnDisplayRAM[0] | bitFie->fhNumRam1; break;
            case 1u:  logical = UnDisplayRAM[1] | bitFie->fhNumRam2; break;
            case 2u:  logical = UnDisplayRAM[2] | bitFie->fhNumRam3; break;
            default:  logical = UnDisplayRAM[3] | bitFie->fhNumRam4; break;
        }

        DisplayRAM[i].u32 = LCD_Port_LCDRAM(logical);

        Lcd_WriteRam(i,  DisplayRAM[i].u32);
        Lcd_WriteRam((uint8_t)(8u + i), LCD_Port_LCDRAM_HI(logical));
    }
}

