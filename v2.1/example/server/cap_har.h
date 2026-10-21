#ifndef __CAP_HAR_H__
#define __CAP_HAR_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：cap_har.h
 * 作用：储能电容管理 + 电池拔电(拆表)检测 + SWD 调试口开关。
 * 硬件：PA13 复用为储能电容充电控制脚（capEn 高 = 充电开，capDn 低 = 关）；
 *       PA0 (AIN0) 经分压测电池电压、PC0 (AIN10) 测电容电压。
 * 现状：ADC 采样只在生产检测模式里跑一次，结果 ADCdata 全工程只写不读，
 *       正常模式下 ADC 时钟是关着的（不影响待机功耗）。
 * =========================================================================*/

/* ADC 单次测量结果（由 Adc_IRQHandler 填，之后 ADC 立刻被关掉） */
typedef struct{
  uint16_t ADC_value_K;             /* 电池"检测电压"：AIN0 原始值 × 14851 >> 16，
                                     * 目标单位 0.01V（320~420 即 3.20~4.20V）。
                                     * 注意：该结果全工程无人读取，仅调试用。 */
  uint16_t ADC_value_C;             /* 储能电容电压：AIN10 原始 ADC 值（未换算） */
  bool adcEn;                       /* ADC 本次测量是否已完成：true=有新数据可取，
                                     * 取出后应清回 false（当前无人消费） */
}ADCDATA_TypeDef;

/* 上面这个结构的全局实例（在 cap_har.c 里定义，.bss 段） */
extern  ADCDATA_TypeDef ADCdata;

//电容管理
/* 打开储能电容充电（PA13 输出高） */
void capEn(void);
/* 关闭储能电容充电（PA13 输出低）——上电默认就是关闭状态，省电 */
void capDn(void);
/* 上电初始化：关掉 SWD 调试口并把 PA13 配成推挽输出、拉低（电容不充电）
 * 这是整块板子 SWD 失联的根源，必须在 main 之前跑完 */
void cap_har_init(void);
/* SWD 调试口引脚重映射开关
 * num = 1：关闭 SWD 外设时钟（调试口失效，PA13 变成普通 IO）——上电时调用
 * num = 2：恢复 SWD 外设时钟（调试口重新可用）——开盖中断里调用
 * 所以"把表盖打开"就能重新用 J-Link 连上，这是唯一的调试/救砖入口。 */
void SWD_PinRemap(uint8_t num);
/* 启动一次电池电压/电容电压的 ADC 单次测量（内部填 ADCdata 后自动关 ADC）
 * 全工程只有 cmd_Prod_paraEn()（生产检测入口）会调用它。 */
void BatUnplugCheck_Init(void);
#endif
