#ifndef __LCD_SERVER_H__
#define __LCD_SERVER_H__
#include "stdbool.h"
#include "ddl.h"
#include "lcd_har.h"

/* ===========================================================================
 * 文件：lcd_server.h
 * 作用：LCD 显示业务层 —— 提示信息码、生产检测显示码、图标枚举、页面枚举、
 *       显示数据结构 lcd_disp，以及刷页/显示错误/生产检测显示等接口。
 * 显示链路：业务改 lcd_disp（页面号/数值/图标位）→ LCD_DisplayMeterPage(&lcd_disp)
 *           → 各页面函数把内容摆成 BitFie 点阵 → LCD_Show() → LCD_GLASS_DisplayRefresh()
 *           → 写硬件 LCD RAM → 玻璃显示。
 * =========================================================================*/

/* ============ 掩码定义 ============ */
/* lcd_disp.info_bits（32 位提示位）的各位掩码：哪一位置起，lcd_err_code_play()
 * 就按 1<<n 查表显示对应提示/错误码。位序与下面 Info_Code 枚举一致。 */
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
/* 提示信息码：写入 lcd_disp.info_bits（按位），lcd_err_play()/lcd_err_code_play()
 * 按码显示对应文字。注释里的 "Err---xx" 是对外公布的错误编号。 */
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
/* **生产检测**时 LCD 显示的 8 字符内容码。
 * 具体文字由 lcd_server.c 的 Prod_Info_GetString() 给出：
 *   00 "PASS  "  19 "b1_Error"  20 "b2_Error"  21 "E_Error"
 *   22 "88888888"（全显）  23 "--------"（全横杠）  24 "CrC_Err "（CRC 校验失败）
 * 01~18 是逐项参数自检（阀门状态/型号/IP/ID/压力补偿/失联天数/各关阀配置/
 * 近一年累积量/冻结数据/阀门数据/存储索引/APN）。 */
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
	
	Prod_INFO_19,    // b1 Error（外电池电压不在 3.20~4.20V）
	Prod_INFO_20,    // b2 Error（内电池电压不在 3.20~4.20V）
	Prod_INFO_21,    // EEP Error（EEPROM 恢复出厂失败）
	Prod_INFO_22,    // 全显示（所有图标 + 88888888）
	Prod_INFO_23,    // 全横杠（"--------"，生产检测模式启动标志）
	Prod_INFO_24,    // CRC_ERR（固件完整性校验失败）
} PROD_Info_Code;

/* LCD 图标枚举：每个值对应 lcd_server.c 里 UnitInfo[] 映射表的一项
 * （UnitInfo[] 给出该图标所在 COM 号与位位置），用于 Disp_ShowIcon() */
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
/* **LCD 页面枚举**（按键翻页顺序就是这个顺序，共 13 页循环）
 * 主循环/按键调用 Lcd_play_t(1) 时 lcdPy++，到 NUM 就回绕到 0。 */
typedef enum 
{
	TEMPERATURE           = 0,		//累积量
	FLOW             		  ,		//瞬时流量
	LCD_BAL								,		//余额
	LCD_PRICE							,		//单价
	TEMP  					  		,		//温度
	VOLTAGEMV							,		//外电池电压（LCD 上显示 "bat1 xxx"）
	VOLTAGEMV2						,		//内电池电压（LCD 上显示 "bat2 xxx"）
	METERID 							,		//表号
	METERID2 							,		//表号2
	WAREVER								,		//型号版本号
	LCD_DATE							,		//日期
	LCD_TIME							,		//时间
	LCD_CRC								,		//crc16校验值
	NUM										,		//最大值（页面总数）
}LCDPageList_TypeDef;

// LCD 显示数据结构体 (仪表专用)
/* 整屏显示数据（全局实例 lcd_disp，.bss 段，52 字节）
 * 业务层只改这里的字段，刷页时 LCD_DisplayMeterPage() 负责把它翻译成点阵。 */
typedef struct {
		LCDPageList_TypeDef lcdPy;	//模式    /* 当前显示哪一页（键 Lcd_play_t 翻页） */
    // 工况类型
		char ID[15];//表号                    /* 表号字符串（分两页显示，每页 7 位） */
		uint16_t bal;			//余额            /* 余额值（当前协议未启用，恒 0） */
		uint8_t batNum;//电池选项 1=外电，2=内电  /* 电池页显示哪一个：1=外电池(bat1) 2=内电池(bat2) */
		uint8_t idNum;	//表号页 0=第一页，1=第二页  /* 表号第几页 */
		BitFie bitFie; //标志现实                     /* 点阵位图：4 个 COM 的段数据 */
		uint8_t lcd_time[6];                        /* 当前时间缓存（时:分:秒:日:月:年） */
		uint32_t  info_bits; //错误码显示位           /* 提示/错误位（掩码见上面 INFO_BIT_xxx） */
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
/* 上面这个结构的全局实例（在 lcd_server.c 里定义） */
extern LCD_DisplayTypeDef lcd_disp;

/* 翻页
 * num = 1：下一页（lcdPy++，到 NUM-1 后回绕到 0）
 * 其它值 ：直接回到第 0 页
 * 按键中断里通过 lcdPageSwitch(1) 调用它。 */
void Lcd_play_t(uint8_t num);
/* **按 lcd_disp.lcdPy 刷新一屏**：switch 到对应页面的绘制函数，
 * 画完后由页面函数调用 LCD_Show() 推到玻璃上。主循环里 cmd_lcdPly 会调用它。 */
void LCD_DisplayMeterPage(LCD_DisplayTypeDef *disp);
/* 置起一条提示位（mask 为 INFO_BIT_xxx 掩码，可多位或起来） */
void LCD_err_Info_Set(uint32_t mask);
/* 清除一条提示位 */
void LCD_err_Info_Clr(uint32_t mask);
/* 查询一条提示位是否置起，返回 true=置起 */
bool LCD_err_Chk(uint32_t mask);
/* 显示一条提示信息（把对应位写进 lcd_disp.info_bits 并立即刷新显示） */
void lcd_err_play(Info_Code code);
/* **生产检测显示**：把指定提示码的文字（8 个字符）显示到 LCD 上；
 * 其中 Prod_INFO_22 会额外把所有图标点亮（全显测试）。 */
void lcd_prod_test(PROD_Info_Code code);
/* 扫描 lcd_disp.info_bits，若有置位就显示最低位对应的提示并返回 true
 * 返回 false = 当前没有任何提示要显示 */
bool lcd_err_code_play(void);
#endif
