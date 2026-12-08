#include "lcd_server.h"
#include "umu_data.h"
#include "common_util.h"
#include "time_har.h"
#include "params_data.h"
#include "comm_ht_server.h"


LCD_DisplayTypeDef lcd_disp;

static uint8_t bcd2uint8(uint8_t bcd)
{
    // 高4位 ×10 + 低4位
    return ((bcd >> 4) & 0x0F) * 10 + (bcd & 0x0F);
}
/*==================================================================================================*/
const LCDUnitMAP_TypeDef UnitInfo[DECODE_TAB_NUM] =
{
    {1,0}, 
		{2,0}, 
		{3,0}, 
		{4,0}, 
		{1,1}, 
		{1,3}, 
		{4,5}, 
		{1,7}, 
		{1,9}, 
		{4,11}, 
		{1,13}, 
		{1,15}, 
		{1,17}, 
		{2,17}, 
		{3,17}, 
		{4,17}, 
		{1,18}, 
		{2,18}, 
		{3,18}, 
		{4,18}, 
		{1,19}, 
		{2,19}, 
		{3,19}, 
		{4,19}, 
		{1,20}, 
		{2,20}, 
		{3,20}, 
		{4,20}, 
		{1,21}, 
		{2,21}, 
		{3,21}, 
		{4,21},
};
/*==================================================================================================*/
//显示内容
static const char* Info_GetString(Info_Code code)
{
    switch(code)
    {
        case INFO_00:       return "Ld_Err00";          // 电池低电
        case INFO_01:       return "Ld_Err01";          // 搜不到信号
        case INFO_02:       return "Ld_Err02";          // 数据没应答
        case INFO_03:       return "Ld_Err03";          // 数据收发中断，没有收到结束帧
        case INFO_04:       return "Ld_Err04";          // 数据秘钥错误
        case INFO_05:       return "Ld_Err05";          // 没有电话卡
				case INFO_0:				return "Err---11"; 		//普通关阀		
        case INFO_1:        return "Err---15";    // 无线关阀，通过无线关阀时显示
        case INFO_2:        return "Err---16";    // 漏气关阀
        case INFO_3:        return "Err---17";    // 电量不足关阀，需更换电池
        case INFO_4:        return "Err---27";    // 远程强制开阀，需解除阀控才能恢复正常
        case INFO_5:        return "Err---28";    // 按键开阀
        case INFO_6:        return "Err--28L";  // 小流量关阀
        case INFO_7:        return "Err---31";    // 反向流量关阀（按键开阀）
        case INFO_8:        return "Err---32";    // 超声波流道故障关阀（按键开阀）
        case INFO_9:        return "Err---34";    // 失联关阀
        case INFO_10:       return "Err---35";    // 开盖关阀
        case INFO_11:       return "Err---36";    // 拆表故障（介质异常）
        case INFO_12:       return "Err---38";    // 阀门故障（直通用气）
        case INFO_13:       return "  EE-F01";      // 大流量关阀
        case INFO_14:       return "   SLEEP";       // 长时间不用气关阀
        case INFO_15:       return " Ld_SUCC";     // 按键登录数据上传成功后显示
				case INFO_16:       return " GPRS-Ld";     // 网络登录-显示2秒
				case INFO_17:       return "  LEd-ON";     // LED开-显示2秒
				case INFO_18:       return " LEd-OFF";     // LED关-显示2秒
        default: return 0;
    }
}

static const char* Prod_Info_GetString(PROD_Info_Code code)
{
    switch(code)
    {
		case Prod_INFO_00:       return "  PASS  ";    // 00：PASS
		case Prod_INFO_01:       return "F_Er01  ";    // 00：读取阀门状态
		case Prod_INFO_02:       return "F_Er02  ";    // 00：基表型号/生产配置
		case Prod_INFO_03:       return "F_Er03  ";    // 00：IP
		case Prod_INFO_04:       return "F_Er04  ";    // 00：ID
		case Prod_INFO_05:       return "F_Er05  ";    // 00：压力补偿
		case Prod_INFO_06:       return "F_Er06  ";    // 00：失联天数
		case Prod_INFO_07:       return "F_Er07  ";    // 00：小流量关阀配置
		case Prod_INFO_08:       return "F_Er08  ";    // 00：大流量关阀配置
		case Prod_INFO_09:       return "F_Er09  ";    // 00：长时间不用气关阀配置
		case Prod_INFO_10:       return "F_Er10  ";    // 00：上传时间配置
		case Prod_INFO_11:       return "F_Er11  ";    // 00：冻结参数配置
		case Prod_INFO_12:       return "F_Er12  ";    // 00：密钥参数配置
		case Prod_INFO_13:       return "F_Er13  ";    // 00：开盖检测配置
		case Prod_INFO_14:       return "F_Er14  ";    // 00：近一年累积量
		case Prod_INFO_15:       return "F_Er15  ";    // 00：上传冻结数据
		case Prod_INFO_16:       return "F_Er16  ";    // 00：阀门控制数据存储
		case Prod_INFO_17:       return "F_Er17  ";    // 00：存储索引读取
		case Prod_INFO_18:			 return "F_Er18  ";			//读取APN
		case Prod_INFO_19:       return "b1_Error";    // 00：b1 Error
		case Prod_INFO_20:       return "b2_Error";    // 00：b2 Error
		case Prod_INFO_21:       return "E_Error";    // 00：EEP Error	
		case Prod_INFO_22:			 return "88888888";			//全显示		
		case Prod_INFO_23:		 	 return "--------";  //全横杠
		case Prod_INFO_24:		 	 return "CrC_Err ";  //结束		
    default: return 0;
    }
}

/*==================================================================================================*/
// 显示指定标志/图标
void Disp_ShowIcon(LCD_DisplayTypeDef *disp,LCD_Icon_TypeDef icon)
{
	if(disp == NULL) return;

		if(icon> DECODE_TAB_NUM) return;
    uint8_t tempCom = UnitInfo[icon].COM_NUM;
		uint8_t tempPos = UnitInfo[icon].pos;
		
            switch (tempCom)
            {
							case 1:
							{
									disp->bitFie.fhNumRam1 |=(1U<<tempPos);
									break;
							}
							case 2:
							{
									disp->bitFie.fhNumRam2 |=(1U<<tempPos);
									break;
							}
							case 3:
							{
									disp->bitFie.fhNumRam3 |=(1U<<tempPos);
									break;
							}
							case 4:
							{
									disp->bitFie.fhNumRam4 |=(1U<<tempPos);
									break;
							}
					
							default:
									break;
            }		
	
}
/*==================================================================================================*/

void Lcd_play_t(uint8_t num)
{
	if(num==1)
	{
		if(lcd_disp.lcdPy<NUM-1)
		{
			lcd_disp.lcdPy ++;
		}else
		{
			lcd_disp.lcdPy=0;
		}		
	}else
	{
		lcd_disp.lcdPy=0;
	}

}

/*==================================================================================================*/

static void netCommSta_lcd(LCD_DisplayTypeDef *disp)
{
	static uint8_t num=0;
	static uint8_t reei=0;
	if(disp->disp_flag.show_net ==1)
	{
		Disp_ShowIcon(disp,LCD_ICON_S1);
		Disp_ShowIcon(disp,LCD_ICON_G);
		Disp_ShowIcon(disp,LCD_ICON_K5);
		if(upCom.reeiDJ==1)
		{
			Disp_ShowIcon(disp,LCD_ICON_K1);
			Disp_ShowIcon(disp,LCD_ICON_K2);
		}else if(upCom.reeiDJ==2)
		{
			Disp_ShowIcon(disp,LCD_ICON_K1);
			Disp_ShowIcon(disp,LCD_ICON_K2);	
			Disp_ShowIcon(disp,LCD_ICON_K3);			
		}else if(upCom.reeiDJ==3)
		{
			Disp_ShowIcon(disp,LCD_ICON_K1);
			Disp_ShowIcon(disp,LCD_ICON_K2);	
			Disp_ShowIcon(disp,LCD_ICON_K3);		
			Disp_ShowIcon(disp,LCD_ICON_K4);			
		}
		reei = upCom.reeiDJ;
		num=1;
	}else if(num>0)
	{
		num++;
		if(num>=20)
		{
			num=0;
		}
		Disp_ShowIcon(disp,LCD_ICON_G);
		Disp_ShowIcon(disp,LCD_ICON_K5);
		if(reei==1)
		{
			Disp_ShowIcon(disp,LCD_ICON_K1);
			Disp_ShowIcon(disp,LCD_ICON_K2);
		}else if(reei==2)
		{
			Disp_ShowIcon(disp,LCD_ICON_K1);
			Disp_ShowIcon(disp,LCD_ICON_K2);	
			Disp_ShowIcon(disp,LCD_ICON_K3);			
		}else if(reei==3)
		{
			Disp_ShowIcon(disp,LCD_ICON_K1);
			Disp_ShowIcon(disp,LCD_ICON_K2);	
			Disp_ShowIcon(disp,LCD_ICON_K3);		
			Disp_ShowIcon(disp,LCD_ICON_K4);			
		}		
	}
}
/*==================================================================================================*/

static void showValveSta_lcd(LCD_DisplayTypeDef *disp)
{
	if(disp->disp_flag.valve ==1) 
	{
		Disp_ShowIcon(disp,LCD_ICON_CLOSE);
	}else if(disp->disp_flag.valve ==0)
	{
		Disp_ShowIcon(disp,LCD_ICON_OPEN); 
	}	
	
}

/*==================================================================================================*/

static void LCD_Show(char *value,uint8_t len,LCD_DisplayTypeDef *disp)
{
	showValveSta_lcd(disp); //关阀
	if(lcd_disp.disp_flag.BatLow ==1) //电量显示
	{
		Disp_ShowIcon(disp,LCD_ICON_BAT_LOW);//电量低
	}

	netCommSta_lcd(disp);

	LCD_GLASS_DisplayRefresh(value,len,&disp->bitFie);	
}
/*==================================================================================*/
//累积量
static void LCDgkljl(LCD_DisplayTypeDef *disp)
{
	// 1 0 0 0 0 0 0 0
	uint64_t flow = disp->disp_flag.FlowPlay == 1?fst.accuWrkCond:fst.accuStdCond;
		char buffer[9] = {0};
		DDL_ZERO_STRUCT(disp->bitFie); 
		Disp_ShowIcon(disp,LCD_ICON_TOTAL);
		Disp_ShowIcon(disp,LCD_ICON_M3);//立方
		uint8_t plLen =0;
		
		uint32_t total32;
		if(flow<10000000000) 
		{
			SplitResult_t spr_t =  split_u64(flow,2);
			total32 = spr_t.high;
			plLen = u32tostr(total32,buffer,4); 
			Disp_ShowIcon(disp,LCD_ICON_DOT3);
		}else if(flow<100000000000)
		{
			SplitResult_t spr_t =  split_u64(flow,3);
			total32 = spr_t.high;
			plLen = u32tostr(total32,buffer,3); 
			Disp_ShowIcon(disp,LCD_ICON_DOT4);
		}else if(flow<1000000000000) 
		{
			SplitResult_t spr_t =  split_u64(flow,4);
			total32 = spr_t.high;
			plLen = u32tostr(total32,buffer,2); 
			Disp_ShowIcon(disp,LCD_ICON_DOT5);
		}else 
		{
			SplitResult_t spr_t =  split_u64(flow,5);
			total32 = spr_t.high;
			plLen = u32tostr(total32,buffer,1); 
			
		}
		
		LCD_Show(buffer,plLen,disp);	
		
}
/*==================================================================================*/
//瞬时流量 4位小数
static void LCD_flow(LCD_DisplayTypeDef *disp)
{
		char buffer[9] = {0};
		DDL_ZERO_STRUCT(disp->bitFie); 
		uint32_t flow = disp->disp_flag.FlowPlay == 1?fst.wrkQusm:fst.stdQusm;
		if(flow>1000) Disp_ShowIcon(disp,LCD_ICON_OPER);
		Disp_ShowIcon(disp,LCD_ICON_M3);
		Disp_ShowIcon(disp,LCD_ICON_PER_H);
		Disp_ShowIcon(disp,LCD_ICON_FLOW);//
		Disp_ShowIcon(disp,LCD_ICON_DOT2);
		SplitResult_t spr_t =  split_u64(flow,1);
		uint8_t plLen = u32tostr(spr_t.high,buffer,5); 
		LCD_Show(buffer,plLen,disp);	
}

/*==================================================================================*/
//温度
static void LCD_Temp(LCD_DisplayTypeDef *disp)
{
		char buffer[9] = {0};

		DDL_ZERO_STRUCT(disp->bitFie); 
		int16_t total16 = fst.temperature-4000;
		uint32_t tempTemp =0;
		if(total16<0)
		{
			disp->bitFie.fhNumRam3 |=(1U<<7);
			tempTemp = -total16;
		}else
		{
			tempTemp = total16;
		}
		
		Disp_ShowIcon(disp,LCD_ICON_TEMP);//温度
		Disp_ShowIcon(disp,LCD_ICON_TEMP_SYM);//温度
		Disp_ShowIcon(disp,LCD_ICON_DOT4);
		uint8_t plLen = u32tostr(tempTemp,buffer,3); 
		LCD_Show(buffer,plLen,disp);	
}	

/*==================================================================================================*/
//电池电压
static void LCDdcdy(LCD_DisplayTypeDef *disp)
{
	char buffer[10] = {0};
	uint8_t buLen =0;
	DDL_ZERO_STRUCT(disp->bitFie); 

				uint16_t volem = 0;
				//b
				disp->bitFie.fhNumRam2 |= 1<<1;
				disp->bitFie.fhNumRam3 |= 1<<1;
				disp->bitFie.fhNumRam4 |= 1<<1;
				disp->bitFie.fhNumRam2 |= 1<<2;
				disp->bitFie.fhNumRam1 |= 1<<2;
				//a
				disp->bitFie.fhNumRam2 |= 1<<3;
				disp->bitFie.fhNumRam3 |= 1<<3;
				disp->bitFie.fhNumRam4 |= 1<<3;
				disp->bitFie.fhNumRam2 |= 1<<4;
				disp->bitFie.fhNumRam3 |= 1<<4;
				disp->bitFie.fhNumRam4 |= 1<<4;		
				//t
				disp->bitFie.fhNumRam2 |= 1<<5;
				disp->bitFie.fhNumRam3 |= 1<<5;
				disp->bitFie.fhNumRam1 |= 1<<5;				
				disp->bitFie.fhNumRam1 |= 1<<6;
				//1
				if(disp->batNum==1)
				{
					disp->bitFie.fhNumRam2 |= 1<<8;
					disp->bitFie.fhNumRam3 |= 1<<8;
					volem = fst.ebat;
				}else{
					disp->bitFie.fhNumRam4 |= 1<<8;
					disp->bitFie.fhNumRam3 |= 1<<8;
					disp->bitFie.fhNumRam3 |= 1<<7;				
					disp->bitFie.fhNumRam2 |= 1<<7;					
					disp->bitFie.fhNumRam1 |= 1<<8;	
					volem = fst.ibat;
				}
				disp->bitFie.fhNumRam1 |= 1<<13;
				buLen = u32tostr(volem, buffer,3);
				char mv[3] = {buffer[0],buffer[1],buffer[2]};
				LCD_Show(mv,buLen,disp);
}	
/*==================================================================================*/
//表号
static void LCDbiaohaoid(LCD_DisplayTypeDef *disp)
{

	DDL_ZERO_STRUCT(disp->bitFie); 
	disp->bitFie.fhNumRam1 |= 1<<1;
	if(disp->idNum==0) //表号第一页
	{
				disp->ID[0] = 0;  
				char *p = disp->ID;
				for (uint8_t i = 0; i < 7; i++)
				{
						uint8_t temp = g_dev_info.serial_id[i];
						p += snprintf(p, 3, "%02d", bcd2uint8(temp));
				}
		LCD_Show(disp->ID,7,disp);	
	}else//表号第二页
	{
		LCD_Show(&disp->ID[7],7,disp);
	}

}
/*==================================================================================*/
static char NumToStr(uint8_t num)
{
    // 限制范围 0~9，防止乱码
    if(num > 9)
    {
        num = 0;
    }
    // 数字 + '0' = 对应ASCII字符
    return (char)(num + '0');
}

//日期
static void Lcd_Date(LCD_DisplayTypeDef *disp)
{
	char play_date[8]={0};
	DDL_ZERO_STRUCT(disp->bitFie); 
	getTime(disp->lcd_time);
	play_date[0] = NumToStr((disp->lcd_time[0]>>4)&0xF);
	play_date[1] = NumToStr((disp->lcd_time[0]>>0)&0xF);
	play_date[2] = '-';
	play_date[3] = NumToStr((disp->lcd_time[1]>>4)&0xF);
	play_date[4] = NumToStr((disp->lcd_time[1]>>0)&0xF);
	play_date[5] = '-';
	play_date[6] = NumToStr((disp->lcd_time[2]>>4)&0xF);
	play_date[7] = NumToStr((disp->lcd_time[2]>>0)&0xF);
	LCD_Show(play_date,8,disp);	
	}
/*==================================================================================*/
//时间
static void Lcd_Time(LCD_DisplayTypeDef *disp)
{
	char play_date[8]={0};
	DDL_ZERO_STRUCT(disp->bitFie); 

	
	play_date[0] = NumToStr((disp->lcd_time[3]>>4)&0xF);
	play_date[1] = NumToStr((disp->lcd_time[3]>>0)&0xF);
	play_date[2] = ' ';
	play_date[3] = NumToStr((disp->lcd_time[4]>>4)&0xF);
	play_date[4] = NumToStr((disp->lcd_time[4]>>0)&0xF);
	play_date[5] = ' ';
	play_date[6] = NumToStr((disp->lcd_time[5]>>4)&0xF);
	play_date[7] = NumToStr((disp->lcd_time[5]>>0)&0xF);
	
	disp->bitFie.fhNumRam2 |= 1<<21;
	disp->bitFie.fhNumRam4 |= 1<<5;
	disp->bitFie.fhNumRam4 |= 1<<11;
	LCD_Show(play_date,8,disp);	
	
}
/*==================================================================================*/
//型号版本号
//    "G4",  // 0x00
//    "G1.6",       // 0x01
//    "G2.5",       // 0x02
//    "G4",         // 0x03
//    "G6",         // 0x04
//    "G10",        // 0x05
//    "G16",        // 0x06
//    "G25",        // 0x07
//    "G40"         // 0x08
static void LCD_Mod_Dev(LCD_DisplayTypeDef *disp)
{
	char buffer[8] = {' ',' ',' ',' ',' ',' ',' ',' '};

	DDL_ZERO_STRUCT(disp->bitFie); 	
	const char *tempVer =meterModelTable[g_dev_info.model];
	uint8_t len = strlen(tempVer);
	for(uint8_t i=0;i<len;i++)
	{
		if(i>4) break;
		buffer[i] = tempVer[i];
	}
	
	uint16_t ver = g_dev_info.sw_ver;
	if (ver >= 1000) {
		buffer[4] = (char)('0' + (ver / 1000) % 10);
		buffer[5] = (char)('0' + (ver / 100) % 10);
		buffer[6] = (char)('0' + (ver / 10) % 10);
		buffer[7] = (char)('0' + ver % 10);
	} else if (ver >= 100) {
		buffer[4] = (char)('0' + (ver / 100) % 10);
		buffer[5] = (char)('0' + (ver / 10) % 10);
		buffer[6] = (char)('0' + ver % 10);
	} else if (ver >= 10) {
		buffer[4] = (char)('0' + (ver / 10) % 10);
		buffer[5] = (char)('0' + ver % 10);
	} else {
		buffer[4] = (char)('0' + ver % 10);
	}

	if (ver >= 1000) {
		Disp_ShowIcon(disp,LCD_ICON_DOT4);
		Disp_ShowIcon(disp,LCD_ICON_DOT5);
	} else {
		Disp_ShowIcon(disp,LCD_ICON_DOT3);
		Disp_ShowIcon(disp,LCD_ICON_DOT4);
	}
	LCD_Show(buffer,8,disp);
	return;
}

static void LCD_CRC_Dev(LCD_DisplayTypeDef *disp)
{
	char buffer[8] = {'C','-',' ',' ',' ',' ',' ',' '};

	DDL_ZERO_STRUCT(disp->bitFie); 	
	
	snprintf(&buffer[2], 5, "%04X", g_dev_info.CRC16);
	LCD_Show(buffer,8,disp);
	return;
}
/*==================================================================================================*/
//显示状态机

void LCD_DisplayMeterPage(LCD_DisplayTypeDef *disp)
{
	switch (disp->lcdPy)
	{	
		case TEMPERATURE:		//标况累积量,保留3位小数
				LCDgkljl(disp);
		break;
/*------------------------------------------------------------------------------------------------------*/
	case FLOW:		//瞬时流量
		LCD_flow(disp);
		break;
/*------------------------------------------------------------------------------------------------------*/	
	case LCD_BAL:		//余额,显示条件：1启用显示，2已开户，3非计量模式
//		if(valveC.term.cf.term.show_balance_price&&terminal_S.term.open_account&&becR.bcr.jl_lb>0) //启用显示当前余额//余量
//		{
//			lcd_bal(becR.bcr.balance_quantity);
//			break;
//		}
		disp->lcdPy=LCD_PRICE;
/*------------------------------------------------------------------------------------------------------*/	
	case LCD_PRICE:		//单价,显示条件：1启用显示，2已开户，3开启虚拟计费功能，4金额计费模式
//		if(valveC.term.cf.term.show_balance_price&&terminal_S.term.open_account&&valveC.term.cf.term.virtual_billing&&becR.bcr.jl_lb==2) //启用显示当前单价
//		{
//			lcd_price(becR.bcr.bal_dq);
//			break;
//		}
		disp->lcdPy=TEMP;		
/*------------------------------------------------------------------------------------------------------*/	
	case TEMP:		//温度

		LCD_Temp(disp);
		break;
/*------------------------------------------------------------------------------------------------------*/	
	case LCD_DATE: //日期

				Lcd_Date(disp);	
	
		break;
/*------------------------------------------------------------------------------------------------------*/	
	case LCD_TIME: //时间
			Lcd_Time(disp);	
		break;	
/*------------------------------------------------------------------------------------------------------*/	
	case METERID:		//表号

		disp->idNum=0;
				LCDbiaohaoid(disp);
	break;
	
/*------------------------------------------------------------------------------------------------------*/	
	case METERID2:		//表号2
		disp->idNum=1;
				LCDbiaohaoid(disp);
	break;	
/*------------------------------------------------------------------------------------------------------*/	
	case VOLTAGEMV:		//外池电压
		disp->batNum=1;
			LCDdcdy(disp);
				
		break;
/*------------------------------------------------------------------------------------------------------*/	
	case VOLTAGEMV2: //内电电池
		disp->batNum=2;
			LCDdcdy(disp);
	break;

/*------------------------------------------------------------------------------------------------------*/		
	case WAREVER: //型号 版本号 2.5
			LCD_Mod_Dev(disp);
				break;
	case LCD_CRC: //CRC校验码
			LCD_CRC_Dev(disp);
		
			break;
/*------------------------------------------------------------------------------------------------------*/	
	case NUM:
		break;
	default:
		disp->lcdPy= TEMPERATURE;	
		break;
	
		}
}

/*==================================================================================================*/
inline void LCD_err_Info_Set(uint32_t mask)
{
    lcd_disp.info_bits |= mask;
}

inline void LCD_err_Info_Clr(uint32_t mask)
{
    lcd_disp.info_bits &= ~mask;
}

inline bool LCD_err_Chk(uint32_t mask)
{
    return (lcd_disp.info_bits & mask) ? true : false;
}
/*==================================================================================================*/
// 扫描 lcd_disp.info_bits，返回最低位置位的枚举值
// 无置位时返回 0xFF
uint8_t LCD_err_GetCode(void)
{
    uint8_t i;
    
    for (i = 0; i < 25; i++) {
        if (LCD_err_Chk(1UL << i)) {
            return i;  // 位位置 = 枚举值
        }
    }
    return 0xFF;
}

/*==================================================================================================*/
//故障码显示
bool lcd_err_code_play(void)
{
	if(lcd_disp.info_bits==0) return false;
	return true;
}

void lcd_code_play(void)
{
	uint8_t code = LCD_err_GetCode();
	if(code==0xFF) return;
	lcd_err_play(code);	
}

/*==================================================================================================*/
//错误码和其他显示//硬件错误时交替显示

void lcd_err_play(Info_Code code)
{

	const char *tempPl = Info_GetString(code);
	char buffer[8] = {tempPl[0],tempPl[1],tempPl[2],tempPl[3],tempPl[4],tempPl[5],tempPl[6],tempPl[7]};
	DDL_ZERO_STRUCT(lcd_disp.bitFie); 	
	LCD_Show(buffer,8,&lcd_disp);
	
}

/*==================================================================================================*/
//生产测试
void lcd_prod_test(PROD_Info_Code code)
{

	const char *tempPl = Prod_Info_GetString(code);
	char buffer[8] = {tempPl[0],tempPl[1],tempPl[2],tempPl[3],tempPl[4],tempPl[5],tempPl[6],tempPl[7]};

	DDL_ZERO_STRUCT(lcd_disp.bitFie);
	if(code == Prod_INFO_22)
	{
		for(uint8_t i=0;i<LCD_ICON_MAX;i++)
		{
			Disp_ShowIcon(&lcd_disp,i);//全显
		}		
	}
	LCD_Show(buffer,8,&lcd_disp);
}

/*==================================================================================================*/

