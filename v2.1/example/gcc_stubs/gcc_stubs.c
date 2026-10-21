/* ===========================================================================
 * gcc_stubs.c —— EIDE / arm-none-eabi-gcc 构建用的「剩余缺口」桩
 * ---------------------------------------------------------------------------
 * 说明（重要，改过一轮）：
 *
 *   原来这里有 21 个桩，顶替 err_server.c / eep_server.c 后半 / common_util.c /
 *   lcd_har.c / sys_run.c 里缺失的实现。后来发现 HC32L17X.lib 里其实**带着
 *   这些模块的预编译目标文件**，而它们是标准 ELF32/ARM EABI 格式，
 *   且「零 ARMCC 专有依赖」（只引用 __aeabi_* 和工程内符号），
 *   所以 GCC 可以直接链接：
 *
 *     libhc32l17x_prebuilt.a  ← 由 HC32L17X.lib 抽出，含
 *        common_util_bin.o   工具函数/AES
 *        params_data_bin.o   参数初始化
 *        lcd_har_bin.o       LCD 段码映射
 *        err_server.o        故障判定 / 自动关阀 / 事件记录   ← 真实代码
 *        eep_server_bin.o    EEPROM 参数读写 / 冻结 / 历史    ← 真实代码
 *        sys_run_bin.o       callbackInit(10个回调) /         ← 真实代码
 *                            cmd_logicJudge / ChkFlowFault
 *
 *   所以本文件现在只保留「库里确实没有」的部分：
 *     host_pc_ht_server.c 和 comm_ht_server.c 的预编译目标文件依赖
 *     ARMCC 微库的内部 printf 符号（_printf_str / __2snprintf 等），
 *     GCC 无法提供，这两个模块仍然用空桩顶替。
 *
 *   ⇒ 结果：EIDE 构建出来的固件**除「上位机协议」和「4G 上报」外，功能完整**。
 *
 *   ！！仍然不要当量产固件用：网络/上位机不通，且桩函数无实现。
 *   ！！正式固件请用 Keil 工程 v2.1/example/MDK/HC32L17X.uvprojx。
 * ===========================================================================*/

#include "ddl.h"
#include "host_pc_ht_server.h"
#include "comm_ht_server.h"
#include "params_data.h"
#include "umu_data.h"

/* ===================== 全局变量 ===================== */

/* comm_ht_server.c 里的上报对象（该模块的 .o 依赖 ARMCC printf，未链接） */
UpCommObj upCom;

/* ===================== 上位机 / 网络（host_pc_ht_server.c 未链接） ===================== */

void sendBaseData(uint8_t *data, const uint8_t len)
{
    (void)data;
    (void)len;
}

void Host_Ht_Start(void)
{
}

void Host_Ht_End(void)
{
}

bool Host_ParseFrame(void)
{
    return false;
}

void ComStateInit(void)
{
}

bool Net_Run(void)
{
    return false;     /* false = 本次上报未完成，主循环会继续保持 cmd_net 位 */
}

bool Read_FreezeData(void)
{
    return false;
}

/* ===================== 产测执行回调注册（comm_ht_server.c 未链接） ===================== */

void drv_Exec_0x00C5_register_cb(void (*cb)(void))
{
    (void)cb;
}

/* ===================== 4G 通信业务（comm_ht_server.c 未链接） ===================== */

uint8_t Up_Command(UpCommObj *comm)
{
    (void)comm;
    return 0;
}

bool ec800mClose(void)
{
    return false;
}

/* ---- 回调注册（host_pc_ht_server.c 未链接，sys_run_bin.o 需要这两个符号） ---- */

void drv_lcd_refr_register_cb(void (*cb)(void))
{
    (void)cb;        /* 原作用：注册 LCD 刷新回调 */
}

void drv_FreeData_register_cb(void (*cb)(void))
{
    (void)cb;        /* 原作用：注册冻结数据处理回调 */
}
