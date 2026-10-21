#ifndef __LCD_HAR_H__
#define __LCD_HAR_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：lcd_har.h
 * 作用：LCD 玻璃（段码屏）底层驱动 —— 段码/COM 配置、逻辑段到物理 SEG 的映射、
 *       以及把"点阵位图"刷新进 LCD RAM。
 * 硬件：HC32L196 内置段码 LCD 控制器，4 COM × 32 SEG（双 bank 共 64 段）。
 *       本板玻璃只连接物理 SEG0~8、SEG11~19、SEG44~47，共 22 条段线。
 * 关键点：
 *   POEN0/POEN1（段输出使能）是**低电平有效** —— 写 0 才是使能该段输出。
 *   LCD RAM0~RAM7 = COM0~7 × SEG0~31，RAM8~RAM15 = COM0~7 × SEG32~63，
 *   所以物理 SEG44~47 落在第二个 bank，必须同时写 RAM8+ 才不会缺段。
 * =========================================================================*/

/* 点阵解码表条目数（BitmapType0Tbl 表长，见 lcd_har.c） */
#define DECODE_TAB_NUM  33
/* 待映射到实际端口的中间数据（4 个 32 位字 = 4 个 COM） */
extern uint32_t UnDisplayRAM[4];//待映射到实际端口的数据
/* LCD 一个 COM 的 32 位段数据（4 个 COM 组成一屏：DisplayRAM[0..3]）
 * 实际硬件是 8 个 COM，但本板 duty=4，只用 COM0~3，所以这里只做了 4 个 */
typedef union{
  uint32_t u32;                  /* 整体 32 位：一个 COM 上 32 个 SEG 的亮灭 */

	 struct
	 {
    uint32_t LCDRAM3;            /* COM4 对应的段数据（duty=4 时未使用） */
		
   }COM4_BitField;									
	 struct
	 {
    uint32_t LCDRAM2;            /* COM3 对应的段数据 */
		
   }COM3_BitField;									
	 struct
	{
    uint32_t LCDRAM1;            /* COM2 对应的段数据 */
		
  }COM2_BitField;	 									
	struct
	{
    uint32_t LCDRAM0;            /* COM1 对应的段数据 */
		
  }COM1_BitField;									
	
}Display_TypeDef;
/* LCD 显示影子寄存器：DisplayRAM[i] 是第 i 个 COM 的 32 位段数据，
 * 刷新时会被写进硬件 LCD RAM（前几个字写 bank0，物理 SEG44~47 写 bank1） */
extern Display_TypeDef DisplayRAM[4];


/* 数码管字形类型 */
//数码管
typedef enum{
  DigitType0 = 0,            /* 普通 7 段数码管 */
  DigitType1 = 1            //中间有：的数码管   /* 带中间冒号的数码管 */
}DigitType_TypeDef;


/* 数码管位置描述：第几个字符位 + 该位用哪种字形 */
typedef struct{
  uint8_t pos;                   /* 数码管在整屏中的位置序号（第几个字符） */
  DigitType_TypeDef DigitType;   /* 该位的字形类型（是否带冒号） */
}Digit_TypeDef;

/* 页面元素 -> 硬件位置的映射表条目
 * COM_NUM : 该字形占用的 COM 号（0~3）
 * pos     : 该字形在这个 COM 上占的起始位（0~31） */
typedef struct
{
  uint8_t COM_NUM;
  uint8_t pos;
}LCDPageMAP_TypeDef;

/* 小数点开关状态 */
typedef enum
{
  POINT_OFF = 0,             /* 小数点灭 */
  POINT_ON = 1               /* 小数点亮 */
}Point_TypeDef;
  
/* 小数点信息：亮灭 + 位置 */
typedef struct{
  Point_TypeDef point;       /* 亮/灭 */
  uint8_t pos;               /* 小数点对应的位位置 */
}PointInfo_TypeDef;

/* 单位图标寄存器（kPa / m3 / h / $ / ℃ 五个图标，其余位保留） */
typedef union{
  uint8_t u8;                /* 整体 8 位，每一位对应一个单位图标 */
  struct{
    uint8_t kPa:        1;     /* 压力单位 kPa */
    uint8_t m3:         1;     /* 体积单位 m3 */
    uint8_t h:          1;     /* 流量单位 h（每小时） */
    uint8_t $:          1;      //Price   /* 金额单位（余额/单价页显示） */
    uint8_t Centigrade: 1;      //Temperature  /* 温度单位 ℃ */
    uint8_t Reserved:   3;      /* 保留 */
  }BitField;
}LCDUnit_TypeDef;


/* 单位图标 -> 硬件位置的映射表条目
 * COM_NUM : 该图标所在的 COM 号
 * pos     : 该图标在该 COM 上的位位置 */
typedef struct{
  uint8_t COM_NUM;
  uint8_t pos;
}LCDUnitMAP_TypeDef;

/* 冒号样式 */
typedef enum
{
  dn = 0,	//不带“：”  /* 不显示冒号 */
  en = 1	//带“：”    /* 显示冒号 */
}Point_EN;

/* 点阵字形表条目：字符 + 它在解码表 BitmapType0Tbl 里的下标（7 位，最大 33） */
typedef struct{
  char Character;            /* ASCII 字符本身 */
  uint8_t Mapping:	7;       /* 该字符对应的点阵数据在 BitmapType0Tbl[] 中的序号 */
}Bitmap_TypeDef;


  
/*****************************************
**网络连接部分
*****************************************/
/* 无线连接状态（LCD 上信号/联网图标用） */
typedef enum
{
  WIRELESSCONNECT_OFF = 0,   /* 未连接 */
  WIRELESSCONNECT_ON = 1     /* 已连接 */
}WirelessConnect_TypeDef;




/*****************************************
**基表需要显示的多个页面枚举类型
*****************************************/



/* 一屏要显示的 4 个 COM 的段数据（"点阵位图"）
 * 各 LCD 页面函数把要显示的内容按位摆进这 4 个 32 位字里，
 * 再交给 LCD_GLASS_DisplayRefresh() 刷新到玻璃上。
 * fhNumRam1~4 依次对应 COM0~COM3。 */
typedef struct{
		uint32_t fhNumRam1;      /* COM0 的 32 位段数据 */
		uint32_t fhNumRam2;      /* COM1 的 32 位段数据 */
		uint32_t fhNumRam3;      /* COM2 的 32 位段数据 */
		uint32_t fhNumRam4;      /* COM3 的 32 位段数据 */
}BitFie;


/* LCD 电源/填充控制码 */
typedef enum
{
	LED_ON                = 0,   /* 开显示 */
  LED_OFF               = 1,   /* 关显示 */
  LCD_FILL              = 2    /* 全屏填充（测试用） */
	
}LCD_powONorOFF;

/* LCD 玻璃初始化：引脚复用为 LCD 功能 → 使能 LCD 时钟 → 配置段/COM 使能
 * （POEN0=0xFFF00600、POEN1=0xFE1E1FFF，低有效）→ 配置偏压/占空/时钟/使能
 * → 清屏。上电时由 userSys_Init() 调用一次。 */
void LcdGlassCfg(void);

/* LCD 玻璃初始化（重复声明，与上面等价，历史遗留） */
void LcdGlassCfg(void);
/* **刷新一屏**：把 value 里的 len 个 ASCII 字符 + bitFie 里的图标位
 * 一起摆成点阵，再写进硬件 LCD RAM 让玻璃显示出来。
 * value  : 要显示的数字/字符串（ASCII）
 * len    : 字符个数
 * bitFie : 图标/小数点等位信息（4 个 COM 的段数据）
 * 内部会做"逻辑段 → 物理 SEG"的映射，并同时写 LCD RAM 的两个 bank。 */
void LCD_GLASS_DisplayRefresh(char *value,uint8_t len,BitFie *bitFie);
/* 逻辑段 → 物理 SEG 映射（低 32 段 / bank0）
 * value : 32 位逻辑段数据（bit n = 逻辑段 n 亮灭）
 * 返回  按 s_lcdSegMap[] 重排后的 32 位，直接写 LCD RAM0~7 用 */
uint32_t LCD_Port_LCDRAM(uint32_t value);
/* 逻辑段 → 物理 SEG 映射（高段 / bank1，对应物理 SEG32 及以上）
 * value : 32 位逻辑段数据（bit n = 逻辑段 n+32 的亮灭）
 * 返回  按 s_lcdSegMap[] 重排后的 32 位，直接写 LCD RAM8~15 用
 * 本板物理 SEG44~47 就落在这个 bank，缺了这段屏上会少几个笔画。 */
uint32_t LCD_Port_LCDRAM_HI(uint32_t value);
#endif
