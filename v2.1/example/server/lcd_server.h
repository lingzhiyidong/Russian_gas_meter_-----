#ifndef __LCD_SERVER_H__
#define __LCD_SERVER_H__
#include "stdbool.h"
#include "ddl.h"
#include "lcd_har.h"

/* ============ 掩码定义 ============ */
#define INFO_BIT_LOW_BAT          (1UL << 0)   /* INFO_00  电池低电           */
#define INFO_BIT_NO_SIGNAL        (1UL << 1)   /* INFO_01  搜不到信号         */
#define INFO_BIT_NO_ACK           (1UL << 2)   /* INFO_02  数据没应答         */
#define INFO_BIT_COMM_BREAK       (1UL << 3)   /* INFO_03  数据收发中断       */
#define INFO_BIT_KEY_ERROR        (1UL << 4)   /* INFO_04  数据秘钥错误       */
#define INFO_BIT_NO_SIM           (1UL << 5)   /* INFO_05  没有电话卡         */
#define INFO_BIT_VALVE_NORMAL     (1UL << 6)   /* INFO_0   普通关阀           */
#define INFO_BIT_VALVE_WIRELESS   (1UL << 7)   /* INFO_1   无线关阀           */
#define INFO_BIT_VALVE_LEAK       (1UL << 8)   /* INFO_2   漏气关阀           */
#define INFO_BIT_VALVE_LOWBAT     (1UL << 9)   /* INFO_3   电量不足关阀       */
#define INFO_BIT_VALVE_FORCE_OPEN (1UL << 10)  /* INFO_4   远程强制开阀       */
#define INFO_BIT_VALVE_KEY_OPEN   (1UL << 11)  /* INFO_5   按键开阀           */
#define INFO_BIT_VALVE_SM_FLOW    (1UL << 12)  /* INFO_6   小流量关阀         */
#define INFO_BIT_VALVE_REVERSE    (1UL << 13)  /* INFO_7   反向流量关阀       */
#define INFO_BIT_VALVE_ULTRA      (1UL << 14)  /* INFO_8   超声波流道故障关阀 */
#define INFO_BIT_VALVE_NETLOSS    (1UL << 15)  /* INFO_9   失联关阀           */
#define INFO_BIT_VALVE_COVER      (1UL << 16)  /* INFO_10  开盖关阀           */
#define INFO_BIT_VALVE_TAMPER     (1UL << 17)  /* INFO_11  拆表故障           */
#define INFO_BIT_VALVE_FAULT      (1UL << 18)  /* INFO_12  阀门故障           */
#define INFO_BIT_VALVE_BIGFLOW    (1UL << 19)  /* INFO_13  大流量关阀         */
#define INFO_BIT_VALVE_SLEEP      (1UL << 20)  /* INFO_14  长时间不用气关阀   */
#define INFO_BIT_LD_SUCC          (1UL << 21)  /* INFO_15  按键登录上传成功   */
#define INFO_BIT_GPRS_LD          (1UL << 22)  /* INFO_16  网络登录           */
#define INFO_BIT_LED_ON           (1UL << 23)  /* INFO_17  LED-ON             */
#define INFO_BIT_LED_OFF          (1UL << 24)  /* INFO_18  LED-OFF            */

// 信息码枚举定义
typedef enum
{
    INFO_00 = 0,    // 00：电池低电
    INFO_01,        // 01：搜不到信号
    INFO_02,        // 02：数据没应答
    INFO_03,        // 03:数据收发中断，没有收到结束帧
    INFO_04,        // 04:数据秘钥错误
    INFO_05,        // 05:没有电话卡
		INFO_0,     		// 0	Err---11	普通关阀
    INFO_1,     		// 1	Err---15	无线关阀
    INFO_2,         // 2	Err---16	漏气关阀
    INFO_3,         // 3	Err---17	电量不足关阀
    INFO_4,         // 4	Err---27	远程强制开阀
    INFO_5,         // 5	Err---28	按键开阀---提示可以按键开阀了
    INFO_6,         // 6	Err---28L	小流量关阀
    INFO_7,         // 7	Err---31	反向流量关阀
    INFO_8,         // 8	Err---32	超声波流道故障关阀
    INFO_9,         // 9	Err---34	失联关阀
    INFO_10,        // 10	Err---35	开盖关阀
    INFO_11,        // 11	Err---36	拆表故障
    INFO_12,        // 12	Err---38	阀门故障
    INFO_13,        // 13	EE-F01	    大流量关阀 1
    INFO_14,        // 14	SLEEP	    长时间不用气关阀 1
    INFO_15,        // 15	LD_SUCC	    按键登录数据上传成功
    INFO_16,         // 16	GPRS-Ld 网络登录
		INFO_17,				// 17 LEd-ON LED
		INFO_18,				// 18 LEd-OFF LED
} Info_Code;

//生产测试
typedef enum
{
  Prod_INFO_00 = 0,// PASS
	Prod_INFO_01,    // 读取阀门状态
	Prod_INFO_02,    // 基表型号/生产配置
	Prod_INFO_03,    // IP
	Prod_INFO_04,    // ID
	Prod_INFO_05,    // 压力补偿
	Prod_INFO_06,    // 失联天数
	Prod_INFO_07,    // 小流量关阀配置
	Prod_INFO_08,    // 大流量关阀配置
	Prod_INFO_09,    // 长时间不用气关阀配置
	Prod_INFO_10,    //上传时间配置 
	Prod_INFO_11,    // 冻结参数配置
	Prod_INFO_12,    // 密钥参数配置
	Prod_INFO_13,    // 开盖检测配置
	Prod_INFO_14,    // 近一年累积量
	Prod_INFO_15,	//	上传冻结数据
	Prod_INFO_16,    //	阀门控制数据存储
	Prod_INFO_17,	//	存储索引读取
	Prod_INFO_18,    //	读取APN
	
	Prod_INFO_19,    // b1 Error
	Prod_INFO_20,    // b2 Error
	Prod_INFO_21,    // EEP Error	
	Prod_INFO_22,    // 全显示
	Prod_INFO_23,    // 全横杠
	Prod_INFO_24,    // CRC_ERR
} PROD_Info_Code;

typedef enum
{
    LCD_ICON_REMAIN    = 0U,   // 余量、余额
    LCD_ICON_OPER      = 1U,   // 运行
    LCD_ICON_TOTAL     = 2U,   // 累计总量
    LCD_ICON_FLOW      = 3U,   // 瞬时流量
    LCD_ICON_ID        = 4U,   // ID
    LCD_ICON_DOT1      = 5U,   // .1
    LCD_ICON_COLON1    = 6U,   // :1
    LCD_ICON_DOT3      = 7U,   // .3
    LCD_ICON_DOT2      = 8U,   // .2
    LCD_ICON_COLON2    = 9U,   // :2
    LCD_ICON_DOT4      = 10U,  // .4
    LCD_ICON_DOT5      = 11U,  // .5
    LCD_ICON_G         = 12U,  // G
    LCD_ICON_S1        = 13U,  // 电话标志
    LCD_ICON_PRESS     = 14U,  // 压力
    LCD_ICON_TEMP      = 15U,  // 温度
    LCD_ICON_K1        = 16U,  // 信号1格
    LCD_ICON_K2        = 17U,  // 信号2格
    LCD_ICON_K3        = 18U,  // 信号3格
    LCD_ICON_K4        = 19U,  // 信号4格
    LCD_ICON_K5        = 20U,  // 信号底部
    LCD_ICON_KPA       = 21U,  // kPa
    LCD_ICON_PER_H     = 22U,  // /h
    LCD_ICON_M3        = 23U,  // m3
    LCD_ICON_CLOSE     = 24U,  // Close
    LCD_ICON_PRICE     = 25U,  // 单价/金额
    LCD_ICON_TEMP_SYM  = 26U,  // ℃
    LCD_ICON_MONEY     = 27U,  // 金额标志
    LCD_ICON_OPEN      = 28U,  // Open
    LCD_ICON_TIME      = 29U,  // Time
    LCD_ICON_GAS_LOW   = 30U,  // 燃气欠压
    LCD_ICON_BAT_LOW   = 31U,  // 电池低电

    LCD_ICON_MAX       = 32U   // 总数量（方便遍历）

} LCD_Icon_TypeDef;


//显示模式
typedef enum 
{
	TEMPERATURE           = 0,		//累积量
	FLOW             		  ,		//瞬时流量
	LCD_BAL								,		//余额
	LCD_PRICE							,		//单价
	TEMP  					  		,		//温度
	VOLTAGEMV							,		//外电池电压
	VOLTAGEMV2						,		//内电池电压	
	METERID 							,		//表号
	METERID2 							,		//表号2
	WAREVER								,		//型号版本号
	LCD_DATE							,		//日期
	LCD_TIME							,		//时间
	LCD_CRC								,		//crc16校验值
	NUM										,		//最大值
}LCDPageList_TypeDef;

// LCD 显示数据结构体 (仪表专用)
typedef struct {
		LCDPageList_TypeDef lcdPy;	//模式
    // 工况类型
		char ID[15];//表号
		uint16_t bal;			//余额
		uint8_t batNum;//电池选项 1=外电，2=内电
		uint8_t idNum;	//表号页 0=第一页，1=第二页
		BitFie bitFie; //标志现实
		uint8_t lcd_time[6];
		uint32_t  info_bits; //错误码显示位
    // 显示开关（控制哪些段码显示）
    struct {
        uint8_t show_net 		:1;   // 联网显示
        uint8_t bat2		 		:1;   // 是否有内电：1=有，0=无
				uint8_t show_std 		:1;	 // 运行标志
				uint8_t FlowPlay 		:1;		//流量显示切换 0=标况，1=工况
				uint8_t show_bal 		:1;		//余额
				uint8_t BatLow	 		:1;		//电量低
				uint8_t GasLow	 		:1;		//欠压
        uint8_t valve  	 		:1;   // 阀门1关，0开
    } disp_flag;

} LCD_DisplayTypeDef;
extern LCD_DisplayTypeDef lcd_disp;

void Lcd_play_t(uint8_t num);
void LCD_DisplayMeterPage(LCD_DisplayTypeDef *disp);
void LCD_err_Info_Set(uint32_t mask);
void LCD_err_Info_Clr(uint32_t mask);
bool LCD_err_Chk(uint32_t mask);
void lcd_err_play(Info_Code code);
void lcd_prod_test(PROD_Info_Code code);
bool lcd_err_code_play(void);
#endif