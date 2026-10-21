#ifndef __KEY_HAR_H__
#define __KEY_HAR_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：key_har.h
 * 作用：按键 + 开盖检测（都用 PF 口的 GPIO 下降沿中断）。
 * 硬件：PF7 = 用户按键（无内部上拉，松开为高）；PF4 = 开盖检测开关。
 * 特点：PF4 的中断里会调用 SWD_PinRemap(2)，也就是"开盖恢复 SWD 调试口"，
 *       这是整块板子唯一的救砖/调试入口。
 * =========================================================================*/

/* 按键（短按/长按）回调函数类型 */
typedef void (*drv_key_t)(void);

/* 注册按键回调（callbackInit() 里注册一次） */
void drv_key_register_cb(drv_key_t cb);

/* 查询按键状态与按键持续时长
 * keyTime : 输出，按键已按住的时长（单位 1 秒，由 LPTIM 秒中断累加）
 * 返回 1=仍在按下（并且 keyTime 有效），0=已松开/没有按键事件 */
uint8_t getKeyFlag(uint8_t *keyTime);

/* 用户按键中断初始化：PF7 配置为输入 + 下降沿中断 */
void App_UserKeyInit(void);

/* 注册开盖检测回调（callbackInit() 里注册一次） */
void drv_coverDet_cb(drv_key_t cb);

/* 读取开盖检测开关的原始电平
 * 返回 true = 表盖处于打开状态，false = 表盖关闭 */
bool getCoverDet(void);
#endif
