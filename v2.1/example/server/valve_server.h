#ifndef __VALVE_SERVER_H__
#define __VALVE_SERVER_H__
#include "stdbool.h"
#include "ddl.h"

/* ===========================================================================
 * 文件：valve_server.h
 * 作用：阀门业务层（把底层 valve_har.c 的"走行程"包装成带状态存盘的业务动作）。
 * 依赖：valve_har.c 里的 Valve_Open()/Valve_Close()（阻塞式，一次走完约 1.2 秒）。
 * =========================================================================*/

/* 远程/上位机阀门控制
 * val : 0 = 开阀，非 0 = 关阀
 * 返回 0=开阀完成，1=关阀完成
 * 内部会清/置对应的故障状态位，并把阀门状态写进 EEPROM；开阀时还会
 * 回调 valve_netUp 通知上层做一次数据上报。 */
uint8_t  ValveCtrl(uint8_t val);

/* 阀门状态变化后"需要上报"的回调函数类型（无参无返回） */
typedef void (*drv_valve_netUp_t)(void);

/* 注册上面那个回调（在 callbackInit() 里被调用一次） */
void drv_valve_netUp_register_cb(drv_valve_netUp_t cb);

/* **生产检测专用**的阀门控制（不涉及故障位/上报，只动作）
 * val : 0 = 开阀，非 0 = 关阀
 * 返回 0=开阀完成，1=关阀完成
 * 生产检测流程里 facNum==3 调 valve_po_ctrl(1) 关阀、facNum==4 调 valve_po_ctrl(0) 开阀。 */
uint8_t valve_po_ctrl(uint8_t val);

/* 关阀业务动作：走完关阀行程 → LCD 显示关阀图标 → 置"阀门已关"状态位 → 存 EEPROM */
void valveClose_Ctrl(void);
#endif
