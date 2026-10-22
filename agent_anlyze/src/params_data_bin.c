/* =============================================================================
 * 复原自：v2.1\example\MDK\HC32L17X.lib  →  params_data_bin.o
 * 原文件名：../bin\params_data_bin.c
 * 原编译机：D:\vs\Lbs_Jj\fdw_bin\v2.1\example\MDK
 * 编译器  ：Arm Compiler for Embedded 6.24 (armclang)，C99，优化目标 Prefer Speed
 * 大小    ：1 个函数 / 200 字节（0xC8）/ 97 条指令
 *
 * 行号与原文件严格对齐（行号取自 .debug_line，可用 raw/params_data_bin.objdump.txt 核对）
 *
 * 标记约定：
 *   [复原] 语义由机器码逐条推出，确定无误
 *   [推测] 语义确定，但具体写法（三元/if-else、sizeof/字面量）为推测
 *   [行号占位] 原文件此行是空行或注释，注释内容已丢失，仅为保持行号对齐
 * ==========================================================================*/

#include "stdint.h"
#include "common_util.h"     /* SplitResult_t, split_u64 */
#include "params_data.h"     /* MonthData_t, monthHistoryMar */

/* -----------------------------------------------------------------------------
 * [复原] MonthHistory_ReadLatestFirst  —— 读"近一年月用量"，最近的排在最前面
 *
 * DWARF 依据：
 *   DW_AT_decl_line = 8，参数 out(MonthData_t*)、volFlow(const uint64_t)
 *   局部：count(uint8_t) 行12、curUsage(uint64_t) 行18、i(uint8_t) 行23、
 *         srcIdx(uint8_t) 行25、tempSpl(SplitResult_t) 行30
 * -------------------------------------------------------------------------- */
void MonthHistory_ReadLatestFirst(MonthData_t out[12], const uint64_t volFlow)
{
    if (out == NULL) return;                                     /* [复原] 行10：cmp r0,#0; beq 出口 */

    uint8_t count = monthHistoryMar.YearData.count;              /* [复原] 行12：ldrb r0,[r7,#81] */

/*[行号占位]*/
    memset(out, 0, sizeof(MonthData_t) * 12);                    /* [复原] 行15：memclr(out, 72) */

/*[行号占位]*/

    uint64_t curUsage;
    /* [复原] 行19：64 位减法 volFlow- startVol，并用 sbcs/adcs 判断借位取 0
     *   无借位(volFlow >= startVol) → curUsage = volFlow - startVol
     *   有借位                      → curUsage = 0                        */
    curUsage = (volFlow >= monthHistoryMar.YearData.startVol)
             ? (volFlow - monthHistoryMar.YearData.startVol) : 0;
/*[行号占位]*/
/*[行号占位]*/
/*[行号占位]*/
    /* [复原] 行23：把 count 取负做循环上界 → for(i=0; i<count; i++) */
    for (uint8_t i = 0; i < count; i++) {
/*[行号占位]*/
        /* [复原] 行25：srcIdx = (writeIdx + 11 - i) % 12
         *   机器码：adds r0, i, writeIdx; adds r0,#11; __aeabi_idivmod(_, 12) 取余
         *   +11 相当于 -1（writeIdx 是"下一个写入位"，最近一条在 writeIdx-1） */
        uint8_t srcIdx = (uint8_t)((monthHistoryMar.YearData.writeIdx + 11 - i) % 12);
        /* [复原] 行26：整条 6 字节记录拷贝 */
        memcpy(&out[i], &monthHistoryMar.YearData.history.month[srcIdx], sizeof(MonthData_t));
/*[行号占位]*/
        /* [复原] 行29：i==0 即最新那个月，要补上"本月尚未归档"的用量 */
        if (i == 0) {
            SplitResult_t tempSpl = split_u64(curUsage, 5);       /* [复原] 行30：第 3 参数 = 5 */
            out[0].useVolume = tempSpl.high;                      /* [复原] 行31：4 字节小端写入 */
        }
    }
}

/* =============================================================================
 * 复原说明 / 注意事项
 * -----------------------------------------------------------------------------
 * 1) 行为总结：
 *      - out 为 NULL 直接返回（不清 buffer）
 *      - 先把 12 条记录全部清零
 *      - curUsage = 本月已用但还没归档的用量（volFlow - startVol，下溢则取 0）
 *      - 从 writeIdx-1 开始倒序填 out[0..count-1]（out[0] = 最近一个月）
 *      - out[0] 的 useVolume 再覆盖成 curUsage 按 5 位小数拆分后的整数部分
 *
 * 2) [推测] 行19 的三元写法：
 *      机器码是"先都置 0，再按借位选择性写入"，这与
 *        (a) 三元表达式   curUsage = cond ? x : 0;
 *        (b) if/else      if (cond) curUsage = x; else curUsage = 0;
 *      编译结果相同，无法区分。此处选三元，因为全部指令都归在行 19 一行上。
 *
 * 3) [推测] memset / memcpy：
 *      机器码调用 __aeabi_memclr / __aeabi_memcpy，是 armclang 把
 *      memset/memcpy 内建优化后的结果；源文件用的是标准库函数。
 *
 * 4) [推测] `sizeof(MonthData_t) * 12`：
 *      机器码是立即数 72，无法区分原文写的是 sizeof 还是字面量 72。
 *
 * 5) 校验方式：
 *      raw/params_data_bin.objdump.txt 里每条指令都带 `params_data_bin.c:行号`，
 *      复原代码的行号与之逐条对得上 → 结构正确。
 * ==========================================================================*/
