#ifndef __LCD_HAR_H__
#define __LCD_HAR_H__
#include "stdbool.h"
#include "ddl.h"
#define DECODE_TAB_NUM  33
extern uint32_t UnDisplayRAM[4];//待映射到实际端口的数据
typedef union{
  uint32_t u32;

	 struct
	 {
    uint32_t LCDRAM3;
		
   }COM4_BitField;									
	 struct
	 {
    uint32_t LCDRAM2;
		
   }COM3_BitField;									
	 struct
	{
    uint32_t LCDRAM1;
		
  }COM2_BitField;	 									
	struct
	{
    uint32_t LCDRAM0;
		
  }COM1_BitField;									
	
}Display_TypeDef;
extern Display_TypeDef DisplayRAM[4];




//数码管
typedef enum{
  DigitType0 = 0,
  DigitType1 = 1            //中间有：的数码管
}DigitType_TypeDef;


typedef struct{
  uint8_t pos;
  DigitType_TypeDef DigitType;
}Digit_TypeDef;

typedef struct
{
  uint8_t COM_NUM;
  uint8_t pos;
}LCDPageMAP_TypeDef;

typedef enum
{
  POINT_OFF = 0,
  POINT_ON = 1
}Point_TypeDef;
  
typedef struct{
  Point_TypeDef point;
  uint8_t pos;
}PointInfo_TypeDef;

typedef union{
  uint8_t u8;
  struct{
    uint8_t kPa:        1;    
    uint8_t m3:         1;
    uint8_t h:          1;
    uint8_t $:          1;      //Price
    uint8_t Centigrade: 1;      //Temperature
    uint8_t Reserved:   3;
  }BitField;
}LCDUnit_TypeDef;


typedef struct{
  uint8_t COM_NUM;
  uint8_t pos;
}LCDUnitMAP_TypeDef;

typedef enum
{
  dn = 0,	//不带“：”
  en = 1	//带“：”
}Point_EN;

typedef struct{
  char Character;
  uint8_t Mapping:	7;
}Bitmap_TypeDef;


  
/*****************************************
**网络连接部分
*****************************************/
typedef enum
{
  WIRELESSCONNECT_OFF = 0,
  WIRELESSCONNECT_ON = 1
}WirelessConnect_TypeDef;





/*****************************************
**基表需要显示的多个页面枚举类型
*****************************************/




typedef struct{
		uint32_t fhNumRam1;
		uint32_t fhNumRam2;
		uint32_t fhNumRam3;
		uint32_t fhNumRam4;
}BitFie;


typedef enum
{
	LED_ON                = 0,
  LED_OFF               = 1,
  LCD_FILL              = 2
	
}LCD_powONorOFF;

void LcdGlassCfg(void);

void LcdGlassCfg(void);
void LCD_GLASS_DisplayRefresh(char *value,uint8_t len,BitFie *bitFie);
uint32_t LCD_Port_LCDRAM(uint32_t value);
uint32_t LCD_Port_LCDRAM_HI(uint32_t value);
#endif