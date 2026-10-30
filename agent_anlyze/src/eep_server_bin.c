/* =============================================================================
 * 复原自：v2.1\example\MDK\HC32L17X.lib  →  eep_server_bin.o
 * 原文件名：../bin\eep_server_bin.c
 * 原编译机：D:\vs\Lbs_Jj\fdw_bin\v2.1\example\MDK
 * 编译器  ：Arm Compiler for Embedded 6.24 (armclang)，C99，Prefer Speed(≈-O1)
 * 大小    ：22 个 .text.* 节 / 3,780 字节 / 1,711 条指令，源码约 900 行
 *
 * ★ 本文件状态：**22/22 全部落码，LCS 总量 1640/1711 = 87.9%**
 *   全部函数：rxBzw / txBzw / Eeprom_Tx_Upload_Free / getTxCrc / Eeprom_Tx_CRC16 /
 *   Eeprom_Rx_CRC / Eeprom_Tx_Year / Eeprom_Rx_Year / readFreezeData / retAddr /
 *   getEveAddr / EEPROM_ReadParam / fram_Idx_RX / read_saveEvent / fram_find_end_addr /
 *   fram_FindAddrByTime / fram_RX_by_count / fram_RX_by_time_range / fram_TX_hour /
 *   saveEvent / MonthHistory_Push / EEPROM_FactoryReset
 *   另有 4 个不在 .text 里的 static 内联助手（hist_capacity / get_oldest_k /
 *   logic_idx_to_addr / get_hist_range），一并复原在本文件里。
 *
 *   ★ 两个关键发现（详见 README 第九节）：
 *     ① Hist_Data_Idx 内层 struct 与 fst 的访问都是**逐字节**的 → 必须是 packed；
 *     ② 原 header 的 LOG_HOUT_LEN 已丢失，从地址链反解 = 16。
 *
 * 标记约定：[复原] 确定 / [推测] 写法推测 / [行号占位] 原内容已丢失
 * ==========================================================================*/

#include <string.h>
#include "stdbool.h"
#include "ddl.h"
#include "i2c_har.h"          /* EEPROM_Read / EEPROM_Write（uint32_t 地址版） */
#include "eep_server.h"
#include "params_data.h"
#include "common_util.h"      /* Crc16Table */
#include "time_har.h"         /* UnixTimestampToBcdTime / Modbus_GetUnixTimestamp / HexToBcd_Byte */

/* FrameStruct_t fst 定义在 HC32L196_WZ_data.h / umu_data.h，但这两个头自己就写着
 * "与 params_data.h 的 MeterModel_e / DEVICE_ID_LEN 重复定义冲突，不要一起 include"，
 * 而本文件必须要 params_data.h 的那些配置块，所以这里按**紧凑结构体视图**只声明用到的字段。
 * ★ 必须是 packed：库里的 fram_TX_hour 是逐字节（LDRB + 移位）读写 fst 的，
 *   只有对齐 1 的 packed 成员才会生成那种代码；用 `*(uint64_t *)` 会变成 LDR/LDM。 */
typedef struct __attribute__((packed))
{
    uint64_t v0;      /* +0  8 字节累积量 */
    uint32_t v8;      /* +8  */
    uint64_t v12;     /* +12 8 字节累积量 */
    uint32_t v20;     /* +20 瞬时量 */
    uint16_t v24;     /* +24 */
    uint16_t v26;     /* +26 温度原始值 */
    uint16_t v28;     /* +28 压力 ×100 */
    uint32_t v30;     /* +30 */
    uint16_t v34;     /* +34 表状态字 */
} FstView_t;
extern FstView_t fst;

/* ★ 原 eep_server.h 里 LOG_HOUT_LEN 已丢失（现在引用它的那套 IDX 与 ADDR 宏编不过）。
 *   从机器码常量反解：ADDR_MONTH_DAY = 56665 + 4*L = 0xDD99 ⇒ L = 16，
 *   而 .bss.hf_idx 恰为 4×16=64 字节、fram_Idx_RX 的索引地址表也按 +16 递增，三者互证。
 *   此处补上，仅为让地址宏可用。 */
#define LOG_HOUT_LEN 16

/* -----------------------------------------------------------------------------
 * 【T1】历史记录区索引块（源 10 ~ 19）
 *
 * DWARF 实证：union，16 字节，成员 data[16] 与 HistData_Hour；
 *             HistData_Hour 结构体 16 字节：start_time+0 / new_time+4 /
 *             new_addr+8 / count+12 / crc16+14。
 *
 * 每个历史区（时/日/月/事件）各一份 → 全局 `Hist_Data_Idx hf_idx[4]`（源 20，64 B，.bss）
 *   hf_idx[0] = 时区   hf_idx[1] = 日区   hf_idx[2] = 月区   hf_idx[3] = 事件区
 * 依据：retAddr() 取 +0x28 = hf_idx[2].new_addr、getEveAddr() 取 +0x38 = hf_idx[3].new_addr。
 * -------------------------------------------------------------------------- */
typedef union
{
    uint8_t data[16];
    struct __attribute__((packed))   /* ★ packed：库里对 new_addr/count 全是逐字节 LDRB/STRB */
    {
        uint32_t start_time;      /* +0  本区起始时间戳 */
        uint32_t new_time;        /* +4  最新一条的时间戳 */
        uint32_t new_addr;        /* +8  下一条写入地址（游标）*/
        uint16_t count;           /* +12 已存条数 */
        uint16_t crc16;           /* +14 本块 CRC16 */
    } HistData_Hour;
} Hist_Data_Idx;

Hist_Data_Idx hf_idx[4];          /* [复原] 源 20，.bss.hf_idx 64 B */

/* -----------------------------------------------------------------------------
 * 【T2】一条事件记录（源 25 ~ 33）
 *
 * DWARF 实证：union 12 字节，成员 `erd`（匿名 struct：eventCode+0 / time+4 / crc16+8，
 * 未 packed，所以 u8 后面有 3 字节填充）与 `erdData[12]`；typedef 名 EventErr。
 * 注意：EEPROM 里实际只存 EVENTERR_LEN=7 字节，CRC 覆盖前 5 字节、校验值落在 +8。
 * -------------------------------------------------------------------------- */
typedef union
{
    struct
    {
        uint8_t  eventCode;       /* +0 事件码 */
        uint32_t time;            /* +4 记录时刻（Unix 时间戳）*/
        uint16_t crc16;           /* +8 本记录 CRC16 */
    } erd;
    uint8_t erdData[12];
} EventErr;

/* -----------------------------------------------------------------------------
 * 【1】rxBzw —— 读"本块有效标志"，判断是否为 IDX_FLAG(0xABAC)（源 35，36 字节）
 *
 *   机器码（.text.rxBzw，18 条）：
 *     v = 0;
 *     EEPROM_Read(addr, (uint8_t *)&v, 2);
 *     v = REV16(v);                     -- 0x14：字节交换
 *     return (v == 0xABAC);             -- 0x16~0x1C：adds/negs/adcs 求 !=
 *
 *   为什么读回来要 REV16：txBzw() 写进去的是 0xACAB。
 *   ⚠ 6.19 会把 `REV16(v) == 0xABAC` 折叠成 `v == 0xACAB`（少一条 rev16 + 一条常量），
 *     所以本节只能到 88.9%。这是编译器版本差异，源码层面消不掉。
 * -------------------------------------------------------------------------- */
bool rxBzw(uint32_t addr)                          /* [复原] 源 35 */
{
    uint16_t v = 0;                                /* [复原] 0x06~0x08 */
    EEPROM_Read(addr, (uint8_t *)&v, 2);           /* [复原] 0x0A~0x0E */
    v = __REV16(v);                                /* [复原] 0x14：rev16 指令 */
    return (v == IDX_FLAG);                        /* [复原] 0x16~0x1C */
}

/* -----------------------------------------------------------------------------
 * 【2】txBzw —— 把"本块有效标志"写成 0xACAB（源 44，20 字节）
 *
 *   ★ 前一版复原写成 `EEPROM_Write(...); return true;` 是错的：
 *     机器码末尾是 `add sp,#8; pop {r7,pc}`，直接返回 EEPROM_Write 的返回值。
 * -------------------------------------------------------------------------- */
bool txBzw(uint32_t addr)                          /* [复原] 源 44 */
{
    uint16_t bzw = 0xACABu;                        /* [复原] 0x04~0x08 */
    return EEPROM_Write(addr, (uint8_t *)&bzw, 2); /* [复原] 0x0A~0x0C */
}

/* -----------------------------------------------------------------------------
 * 【3】Eeprom_Tx_Upload_Free —— 登记"上传冻结数据块"有效标志，然后整块写回（源 54）
 *
 *   先 txBzw(MOD_UPLOAD_FREE_BZ=0x26)，成功再
 *   EEPROM_Write(MOD_UPLOAD_FREE=0x1AA, upLoad_f.data, NET_UPLOAD_FREE_LEN=20)。
 *   0x1AA 是 `movs r0,#213; lsls r0,#1` 算出来的，与 MOD_UPLOAD_FREE 宏值一致 ✓
 * -------------------------------------------------------------------------- */
bool Eeprom_Tx_Upload_Free(void)                   /* [复原] 源 54 */
{
    if (txBzw(MOD_UPLOAD_FREE_BZ))                 /* [复原] 0x04~0x12（txBzw 内联，源 48/50）*/
    {
        return EEPROM_Write(MOD_UPLOAD_FREE, upLoad_f.data, NET_UPLOAD_FREE_LEN); /* [复原] 源 58 */
    }
    return false;                                  /* [复原] 0x26~0x2A */
}

/* -----------------------------------------------------------------------------
 * 【4】crcBz —— 固件 CRC 登记魔数（源 62，.data.crcBz，2 B，初值 0x6825）
 * -------------------------------------------------------------------------- */
static uint16_t crcBz = 0x6825;                    /* [复原] 源 62（objdump -s .data.crcBz = 25 68）*/

/* errDataJs —— 历史区扫描时"CRC 允许错一次"的计数（源 351，.bss.errDataJs，1 B）*/
static uint8_t errDataJs;                          /* [复原] 源 351 */

/* -----------------------------------------------------------------------------
 * 【5】getTxCrc —— 查固件 CRC 是否已登记（源 64，36 字节）
 *
 *   读 EEPROM 0x34（MOD_CRC_ADDR_BZ）2 字节，与 RAM 里魔数 crcBz 比。
 * -------------------------------------------------------------------------- */
bool getTxCrc(void)                                /* [复原] 源 64 */
{
    uint16_t v = 0;                                /* [复原] 0x06~0x08 */
    EEPROM_Read(MOD_CRC_ADDR_BZ, (uint8_t *)&v, 2);/* [复原] 0x0A~0x10 */
    return (v == crcBz);                           /* [复原] 0x14~0x1E */
}

/* -----------------------------------------------------------------------------
 * 【6】Eeprom_Tx_CRC16 —— 登记固件 CRC（源 72，48 字节）
 *
 *   先把魔数 crcBz 写 0x34，成功再把这个 crc 小端写 0x36（MOD_CRC_ADDR）。
 *   机器码是两条 strb + 一次 lsrs → 源码逐字节写，不是 strh 整体存。
 * -------------------------------------------------------------------------- */
bool Eeprom_Tx_CRC16(uint16_t crc)                 /* [复原] 源 72 */
{
    uint8_t temp[2];                               /* [复原] 源 73（栈上 sp+4 两字节）*/

    if (!EEPROM_Write(MOD_CRC_ADDR_BZ, (uint8_t *)&crcBz, 2)) /* [复原] 0x06~0x12 */
    {
        return false;                              /* [复原] 0x28~0x2C */
    }
    temp[0] = (uint8_t)crc;                        /* [复原] 0x16 */
    temp[1] = (uint8_t)(crc >> 8);                 /* [复原] 0x18~0x1A */
    return EEPROM_Write(MOD_CRC_ADDR, temp, 2);    /* [复原] 源 75~76 */
}

/* -----------------------------------------------------------------------------
 * 【7】Eeprom_Rx_CRC —— 读 0x36 里登记的固件 CRC（源 80，28 字节）
 *   v 先预置成 0xFFFF（读失败时就是这个值），再读 0x36。
 * -------------------------------------------------------------------------- */
uint16_t Eeprom_Rx_CRC(void)                       /* [复原] 源 80 */
{
    uint16_t v = 0xFFFFu;                          /* [复原] 0x06~0x08 */
    EEPROM_Read(MOD_CRC_ADDR, (uint8_t *)&v, 2);   /* [复原] 0x0A~0x10 */
    return v;                                      /* [复原] 0x14 */
}

/* -----------------------------------------------------------------------------
 * 【8】Eeprom_Tx_Year —— 登记"近一年月历史"块有效标志，再整块写回（源 88）
 *
 *   txBzw(MOD_YEAR_MONTE_HIST_BZ=0x22) → EEPROM_Write(0xFE, monthHistoryMar, 84)
 *   0x22=34 与 MOD_YEAR_MONTE_HIST_BZ 一致；0xFE=254 与 MOD_YEAR_MONTE_HIST 一致；
 *   0x54=84 与 YEAR_MONTH_HIST_LEN 一致 ✓
 * -------------------------------------------------------------------------- */
bool Eeprom_Tx_Year(void)                          /* [复原] 源 88 */
{
    if (txBzw(MOD_YEAR_MONTE_HIST_BZ))             /* [复原] 0x06~0x14（txBzw 内联）*/
    {
        return EEPROM_Write(MOD_YEAR_MONTE_HIST, monthHistoryMar.yearLen, YEAR_MONTH_HIST_LEN); /* [复原] 源 92 */
    }
    return false;                                  /* [复原] 0x24~0x28 */
}

/* -----------------------------------------------------------------------------
 * 【9】Eeprom_Rx_Year —— 读回"近一年月历史"块并校验（源 97，96 字节）
 *
 * DWARF：局部只有 `uint8_t data[84]`(源 104) 和 `uint16_t crc16`(源 106)，没有 ret 变量
 * → 三个出口都是直接 return 字面量。实测返回值语义：
 *     BZW 标志不对        → 返回 true（1）
 *     读块失败            → 返回 false（0）
 *     记录的 crc16 不符   → 返回 true（1）
 *     校验通过（已 memcpy 回 RAM）→ 返回 false（0）
 * -------------------------------------------------------------------------- */
bool Eeprom_Rx_Year(void)                          /* [复原] 源 97 */
{
    uint8_t  data[YEAR_MONTH_HIST_LEN];            /* [复原] 源 104 */
    uint16_t crc16;                                /* [复原] 源 106 */

    if (!rxBzw(MOD_YEAR_MONTE_HIST_BZ))            /* [复原] 源 99（rxBzw 内联，0x06~0x1E）*/
    {
        return true;                               /* [复原] 0x56 */
    }
    if (!EEPROM_Read(MOD_YEAR_MONTE_HIST, data, YEAR_MONTH_HIST_LEN)) /* [复原] 源 105 */
    {
        return false;                              /* [复原] 0x2C */
    }
    crc16 = Crc16Table(data, YEAR_MONTH_HIST_LEN - 2); /* [复原] 源 106（长度 82 = 0x52）*/
    /* 原机器码是逐字节取：ldrb data[82] / ldrb data[83] / lsls #8 / adds，
     * 说明源码写的就是两个字节拼，而不是 *(uint16_t *) 取半字（那样会出 LDRH）*/
    if ((uint16_t)(data[YEAR_MONTH_HIST_LEN - 2] |
                   ((uint16_t)data[YEAR_MONTH_HIST_LEN - 1] << 8)) != crc16) /* [复原] 源 108 */
    {
        return true;                               /* [复原] 0x42~0x48 */
    }
    memcpy(monthHistoryMar.yearLen, data, YEAR_MONTH_HIST_LEN);   /* [复原] 源 111 */
    return false;                                  /* [复原] 0x58 */
}

/* -----------------------------------------------------------------------------
 * 【10】readFreezeData —— 从"月历史区"顺序读一条 24 字节记录（源 249，52 字节）
 *
 *   机器码实测的两个边界常量 0xDD99 / 0xF580 —— 正好是
 *   ADDR_MONTH_DAY 与 ADDR_MONTH_DAY + 255*24 - 1（最后一条记录起始地址）。
 *   6.24 生成的是"先算夹紧后的值（0xDD99 与 a 取 max）、再判是否变化才写回"，
 *   因为末尾 `str r3,[r0]` 里 r3 在越界时恒为 0xDD99。
 * -------------------------------------------------------------------------- */
bool readFreezeData(uint32_t *addr, FlowDataSva *flow_data)  /* [复原] 源 249 */
{
    uint32_t newAddr;                              /* [复原] 源 251（DWARF 变量名就是 newAddr）*/

    if (flow_data == NULL)                         /* [复原] 0x02~0x04 */
    {
        return false;                              /* [复原] 0x30 */
    }
    newAddr = *addr;                               /* [复原] 0x06 */
    if (newAddr < ADDR_MONTH_DAY)
    {
        newAddr = ADDR_MONTH_DAY;                  /* [复原] 0x08~0x12：max(a, START) */
    }
    if (newAddr > (ADDR_MONTH_DAY + (ADDR_MONTH_DAY_MAX * LOG_DAILY_LEN) - 1u))
    {
        newAddr = ADDR_MONTH_DAY;                  /* [复原] 0x14~0x1A */
    }
    if (*addr != newAddr)
    {
        *addr = newAddr;                           /* [复原] 0x1C~0x24 */
    }
    return EEPROM_Read(newAddr, (uint8_t *)flow_data, sizeof(FlowDataSva)); /* [复原] 0x26~0x2E */
}

/* -----------------------------------------------------------------------------
 * 【11】retAddr —— 取"月历史区"当前写入地址（源 269，8 字节）
 * -------------------------------------------------------------------------- */
uint32_t retAddr(void)                             /* [复原] 源 269 */
{
    return hf_idx[2].HistData_Hour.new_addr;        /* [复原] 0x00~0x04（+0x28）*/
}

/* -----------------------------------------------------------------------------
 * 【12】getEveAddr —— 取事件记录区当前写入地址（源 658，8 字节）
 * -------------------------------------------------------------------------- */
uint32_t getEveAddr(void)                          /* [复原] 源 658 */
{
    return hf_idx[3].HistData_Hour.new_addr;        /* [复原] 0x00~0x04（+0x38）*/
}

/* -----------------------------------------------------------------------------
 * 【13】EEPROM_ReadParam —— 空桩（源 663，4 字节）
 *
 * 机器码只有两条：`MOVS r0,#0 ; BX lr` → **永远返回 0，什么都不加载**。
 *
 * ★ 这是本工程里影响最大的一个"缺口"：
 *   `valveSt.valveState.valve_state` 上电后恒为 0，而库里 `cmd_logicJudge`
 *   驱动阀门要求它是 0x11/0x22/0x33 —— 这正解释了"正常运行中阀门永远不会被驱动"。
 * -------------------------------------------------------------------------- */
uint8_t EEPROM_ReadParam(void)                     /* [复原] 源 663 */
{
    return 0;                                      /* [复原] 0x00~0x02 */
}

/* -----------------------------------------------------------------------------
 * 【14】fram_Idx_RX —— 上电时把四个历史区的索引块从 EEPROM 读回 RAM（源 232，100 字节）
 *
 * 机器码实证：
 *   · 常量池 0x64~0x80 两个 4 项 u32 表 = {0x2A,0x2C,0x2E,0x30} 与 {0x1C7,0x1D7,0x1E7,0x1F7}
 *     → 前者是四个索引区的"有效标志"地址（IDX_*_ADDR_BZ 起，每 +2），
 *       后者是四个索引区本体地址（IDX_*_ADDR，每 +16 = LOG_HOUT_LEN，再次互证 L=16）
 *   · 每区读 16 字节到 hf_idx[i]（`movs r2,#16` = sizeof(Hist_Data_Idx)）
 *   · 循环尾 `cmp r7,#2; bls` → i<=2 时 ret=0、i==3（事件区）时 ret=1；
 *     出口 `movs r0,#1; ands r0,ret` = 返回 (ret && 1)
 *   语义：四个区全读完才返回 true；任何一个区读失败立刻返回 false。
 * -------------------------------------------------------------------------- */
bool fram_Idx_RX(void)                                   /* [复原] 源 232 */
{
    const uint32_t idxAdd_bz[4] = {                      /* [复原] 源 234 */
        IDX_HOUR_ADDR_BZ,  IDX_HOUR_ADDR_BZ + 2,
        IDX_HOUR_ADDR_BZ + 4, IDX_HOUR_ADDR_BZ + 6
    };
    const uint32_t idxAdd[4] = {                         /* [复原] 源 235 */
        IDX_HOUR_ADDR, IDX_DAY_ADDR, IDX_MONTH_ADDR, IDX_EVENT_ADDR
    };
    uint16_t v = 0;                                      /* [复原] 源 237 */
    bool ret = false;                                    /* [复原] 源 238 */

    for (uint8_t i = 0; i < 4; i++)                      /* [复原] 源 236 */
    {
        if (rxBzw(idxAdd_bz[i]))                         /* [复原] 源 238（rxBzw 内联）*/
        {
            if (!EEPROM_Read(idxAdd[i], hf_idx[i].data, sizeof(Hist_Data_Idx)))
            {
                return false;                            /* [复原] 源 240（0x4E）*/
            }
        }
        ret = (i > 2);                                   /* [复原] 源 243（cmp #2 / bls）*/
    }
    return (ret & 1u) ? true : false;                    /* [复原] 源 244（0x58~0x5C）*/
}

/* -----------------------------------------------------------------------------
 * 【15】read_saveEvent —— 按地址读一条事件记录并解析成 errCode[6]（源 635，124 字节）
 *
 * DWARF：局部 `EventErr err`(638) / `uint16_t crc16`(645) / `uint8_t time[6]`(648)。
 *
 * 机器码关键点：
 *   · 两个边界常量 0xF582 / 0xFDB6 = ADDR_EVENT_MONTH / ADDR_EVENT_MONTH_END
 *   · 越界时不是报错，而是把断点续传游标复位：
 *     `upLoad_f+14..17 = 0xF582`（小端两条 strb）+ 清 +16/+17
 *     → 即 upLoad_f.uofree.eventRecAddr = ADDR_EVENT_MONTH
 *   · 事件记录只有 EVENTERR_LEN=7 字节，CRC 覆盖前 5 字节，校验值在 +8（与 EventErr 布局一致）
 *   · ★ CRC 不符时机器码返回的是 1（不是 0）：`cmp r1,r2; bne 出口`，出口 r0 = (crc16 != err.crc16)
 * -------------------------------------------------------------------------- */
bool read_saveEvent(uint32_t addr, uint8_t errCode[6])   /* [复原] 源 635 */
{
    EventErr err;                                        /* [复原] 源 638（sp+12）*/
    uint16_t crc16;                                      /* [复原] 源 645 */
    uint8_t  time[6];                                    /* [复原] 源 648（sp+4）*/

    if (addr < ADDR_EVENT_MONTH)                         /* [复原] 源 637（0xF582）*/
    {
        return false;                                    /* [复原] 0x74 */
    }
    if (addr >= ADDR_EVENT_MONTH_END)                    /* [复原] 源 639（0xFDB6）*/
    {
        upLoad_f.uofree.eventRecAddr = ADDR_EVENT_MONTH; /* [复原] 源 642（四条 strb）*/
        addr = ADDR_EVENT_MONTH;
    }
    if (!EEPROM_Read(addr, (uint8_t *)&err, EVENTERR_LEN)) /* [复原] 源 644（长度 7）*/
    {
        return false;                                    /* [复原] 0x74 */
    }
    crc16 = Crc16Table((uint8_t *)&err, 5);              /* [复原] 源 645（长度 5）*/
    if (crc16 != err.erd.crc16)                          /* [复原] 源 646 */
    {
        return true;                                     /* [复原] 0x70：原文如此 */
    }
    errCode[0] = err.erd.eventCode;                      /* [复原] 源 647 */
    time[0] = 0; time[1] = 0; time[2] = 0;               /* [复原] 源 648（6 字节清零）*/
    time[3] = 0; time[4] = 0; time[5] = 0;
    UnixTimestampToBcdTime(err.erd.time, time);          /* [复原] 源 649 */
    errCode[1] = time[0];                                /* [复原] 源 650 */
    errCode[2] = time[1];                                /* [复原] 源 651 */
    errCode[3] = time[2];                                /* [复原] 源 652 */
    errCode[4] = time[3];                                /* [复原] 源 653 */
    errCode[5] = time[4];                                /* [复原] 源 654 */
    return true;                                         /* [复原] 源 656（0x6E）*/
}

/* -----------------------------------------------------------------------------
 * 【H1~H4】历史区环形缓冲的 4 个 static 内联助手（源 281 / 295 / 313 / 323）
 *
 * 它们没有独立的 .text 节（全部被内联进 fram_* 里），只在 DWARF 里存在，
 * 参数与局部变量名都是实测的：
 *   hist_capacity(baseAddr, endAddr)                  -> 区容量（条）
 *   get_oldest_k(newAddr, baseAddr, capacity, count)  -> 最老一条的逻辑下标
 *   logic_idx_to_addr(idx, oldestK, baseAddr, cap)    -> 逻辑下标 → EEPROM 地址
 *   get_hist_range(js, &baseAddr, &endAddr)           -> js=0 时区 / js=1 日区
 *
 * ★ 区域映射（从 fram_find_end_addr 内联后的常量逐项实测）：
 *     js=0 → base = ADDR_HIST_HOUR  = 0x207, end = ADDR_HIST_HOUR_END = 0xCC9F, 容量 2161
 *     js=1 → base = ADDR_HIST_DAY   = 0xCCA0, end = ADDR_HIST_DAY_END  = 0xDD98, 容量 181
 *   两个容量都是 (end-base)/24 折出来的常量，编译期已折叠成 2161 / 181 字面量。
 * -------------------------------------------------------------------------- */
static uint16_t hist_capacity(uint32_t baseAddr, uint16_t endAddr)  /* [复原] 源 281 */
{
    uint16_t cap = (uint16_t)(((uint32_t)endAddr - baseAddr) / LOG_DAILY_LEN);

    if ((baseAddr + LOG_DAILY_LEN) > endAddr)          /* [复原] 0x52~0x58：连一条都放不下 */
    {
        cap = 1;
    }
    return cap;
}

static uint16_t get_oldest_k(uint32_t newAddr, uint32_t baseAddr,   /* [复原] 源 295 */
                             uint16_t capacity, uint16_t count)
{
    uint16_t n = (count < capacity) ? count : capacity;            /* [复原] 源 297 */
    uint16_t k_new = (uint16_t)((newAddr - baseAddr) / LOG_DAILY_LEN); /* [复原] 源 298 */

    return (uint16_t)((k_new + capacity - ((n - 1) % capacity)) % capacity); /* [复原] 源 301 */
}

static uint32_t logic_idx_to_addr(uint16_t idx, uint16_t oldestK,   /* [复原] 源 313 */
                                  uint32_t baseAddr, uint16_t capacity)
{
    uint16_t k;                                        /* [复原] 源 316 */

    k = (uint16_t)((idx + oldestK) % capacity);
    return baseAddr + ((uint32_t)k * LOG_DAILY_LEN);   /* [复原] 源 317 */
}

static void get_hist_range(uint8_t js, uint32_t *baseAddr, uint32_t *endAddr) /* [复原] 源 323 */
{
    if (js == 1)                                       /* [复原] 源 325 */
    {
        *baseAddr = ADDR_HIST_DAY;
        *endAddr  = ADDR_HIST_DAY_END;
    }
    else
    {
        *baseAddr = ADDR_HIST_HOUR;
        *endAddr  = ADDR_HIST_HOUR_END;
    }
}

/* -----------------------------------------------------------------------------
 * 【17】fram_find_end_addr —— 在时/日历史区里二分查找"最后一条 time < endTime"的记录
 *        （源 405，150 字节）
 *
 * DWARF 局部变量名全是实测的：totalCnt(410) / baseAddr,endAddr(417) / newAddr(420) /
 * capacity(421) / oldestK(431) / left,right(434,435) / R(436)。
 *
 * 语义（逐条从机器码推出）：
 *   · js>1、outAddr 为空、count==0 → 直接返回 0（且 *outAddr=0）
 *   · 先用 get_oldest_k 把"环形缓冲的物理下标"换算成"逻辑下标"起点
 *     （newAddr 是下一条写入地址，减去 base 再 /24 就是当前物理槽位）
 *   · 然后对逻辑下标 [0, min(totalCnt,capacity)-1] 做标准二分，比较读出来的
 *     前 4 字节（time_bcd）与 endTime：
 *          time <  endTime → R = mid; left = mid + 1
 *          time >= endTime → right = mid - 1
 *   · 读到 R != -1 就把它的地址写回 *outAddr 并返回 1
 * -------------------------------------------------------------------------- */
uint8_t fram_find_end_addr(uint8_t js, uint32_t endTime, uint32_t *outAddr)  /* [复原] 源 405 */
{
    uint16_t totalCnt;                                 /* [复原] 源 410 */
    uint32_t baseAddr, endAddr;                        /* [复原] 源 417 */
    uint32_t newAddr;                                  /* [复原] 源 420 */
    uint16_t capacity;                                 /* [复原] 源 421 */
    uint16_t oldestK;                                  /* [复原] 源 431 */
    int32_t  left, right;                              /* [复原] 源 434/435 */
    int32_t  R;                                        /* [复原] 源 436 */
    uint32_t time;

    if (js > 1)                                        /* [复原] 源 407（0x08~0x0C）*/
    {
        return 0;
    }
    if (outAddr == NULL)
    {
        return 0;
    }
    totalCnt = hf_idx[js].HistData_Hour.count;         /* [复原] 0x1C~0x22（+12）*/
    if (totalCnt == 0)                                 /* [复原] 源 411 */
    {
        *outAddr = 0;
        return 0;
    }
    errDataJs = 0;                                     /* [复原] 源 416 */
    get_hist_range(js, &baseAddr, &endAddr);           /* [复原] 源 417（内联）*/
    newAddr  = hf_idx[js].HistData_Hour.new_addr;      /* [复原] 源 420（+8）*/
    capacity = hist_capacity(baseAddr, (uint16_t)endAddr); /* [复原] 源 421（内联）*/
    oldestK  = get_oldest_k(newAddr, baseAddr, capacity, totalCnt); /* [复原] 源 431 */
    left  = 0;
    right = (int32_t)((totalCnt < capacity) ? totalCnt : capacity) - 1;  /* [复原] 源 435 */
    R     = -1;
    while (left <= right)                              /* [复原] 源 438（0xAE 循环头）*/
    {
        int32_t  mid = left + ((right - left) / 2);    /* [复原] 源 440 */
        uint32_t addr = logic_idx_to_addr((uint16_t)mid, oldestK, baseAddr, capacity);
        time = 0;                                      /* [复原] 源 443 */
        if (!EEPROM_Read(addr, (uint8_t *)&time, sizeof(uint32_t))) /* [复原] 源 444 */
        {
            *outAddr = 0;
            return 0;
        }
        if (time < endTime)                            /* [复原] 源 450 */
        {
            R = mid;
            left = mid + 1;
        }
        else
        {
            right = mid - 1;
        }
    }
    if (R == -1)                                       /* [复原] 源 461 */
    {
        *outAddr = 0;
        return 0;
    }
    *outAddr = logic_idx_to_addr((uint16_t)R, oldestK, baseAddr, capacity); /* [复原] 源 469 */
    return 1;
}

/* -----------------------------------------------------------------------------
 * 【18】fram_RX_by_count —— 从"最老一条"开始连续读 readCount 条记录（源 484，118 字节）
 *
 * DWARF 局部变量名实测：totalCnt(489) / baseAddr,endAddr(493) / newAddr(496) /
 * capacity(497) / oldestK(505) / actualRead(507) / startIdx(508) / retLen(510)。
 *
 * 机器码实证：
 *   · js > 2 直接拒绝 —— 这个接口**只服务时/日/月三个区，不含事件区**
 *   · 先取 n = min(totalCnt, capacity)，再取 actualRead = min(readCount, n)，
 *     起点 startIdx = n - actualRead（也就是"倒数 actualRead 条"）
 *   · 循环体里 outBuf 的偏移用的是 `retLen * LOG_DAILY_LEN`（编译器把 i 与 retLen 合一）
 *   · 任何一次读失败立即结束，返回已读成功条数
 * -------------------------------------------------------------------------- */
uint16_t fram_RX_by_count(uint8_t js, uint16_t readCount, uint8_t *outBuf)  /* [复原] 源 484 */
{
    uint16_t totalCnt;                                 /* [复原] 源 489 */
    uint32_t baseAddr, endAddr;                        /* [复原] 源 493 */
    uint32_t newAddr;                                  /* [复原] 源 496 */
    uint16_t capacity;                                 /* [复原] 源 497 */
    uint16_t oldestK;                                  /* [复原] 源 505 */
    uint16_t actualRead;                               /* [复原] 源 507 */
    uint16_t startIdx;                                 /* [复原] 源 508 */
    uint16_t retLen = 0;                               /* [复原] 源 510 */
    uint16_t n;

    if (readCount == 0 || js > 2 || outBuf == NULL)     /* [复原] 源 486（0x08~0x14）*/
    {
        return 0;
    }
    totalCnt = hf_idx[js].HistData_Hour.count;         /* [复原] 0x16~0x22（+12）*/
    if (totalCnt == 0)                                 /* [复原] 源 490 */
    {
        return 0;
    }
    get_hist_range(js, &baseAddr, &endAddr);           /* [复原] 源 493（内联）*/
    newAddr  = hf_idx[js].HistData_Hour.new_addr;      /* [复原] 源 496（+8）*/
    capacity = hist_capacity(baseAddr, (uint16_t)endAddr); /* [复原] 源 497 */
    n = (totalCnt < capacity) ? totalCnt : capacity;    /* [复原] 0x54~0x58 */
    actualRead = (readCount < n) ? readCount : n;      /* [复原] 源 507 */
    startIdx   = n - actualRead;                       /* [复原] 源 508 */
    oldestK = get_oldest_k(newAddr, baseAddr, capacity, totalCnt); /* [复原] 源 505 */
    for (uint16_t i = 0; i < actualRead; i++)          /* [复原] 源 511（0xAC 循环头）*/
    {
        retLen += EEPROM_Read(                         /* [复原] 源 515 */
            logic_idx_to_addr((uint16_t)(startIdx + i), oldestK, baseAddr, capacity),
            outBuf + (retLen * LOG_DAILY_LEN), LOG_DAILY_LEN);
        if (retLen == i)                               /* 读失败（返回值 0）→ 提前结束 */
        {
            break;
        }
    }
    return retLen;                                     /* [复原] 源 520 */
}

/* -----------------------------------------------------------------------------
 * 【19】fram_FindAddrByTime —— 在时/日/月历史区里二分查找"第一条 time >= stTime"的记录
 *        （源 533，135 字节）—— 与 fram_find_end_addr 互为镜像
 *
 * DWARF 局部变量名实测：totalCnt(538) / baseAddr,endAddr(542) / newAddr(545) /
 * capacity(546) / oldestK(553) / left(555) / right(556) / findPos(557)。
 *
 * 与 fram_find_end_addr 的差别（逐条对照机器码）：
 *   · 这里 js 允许 0..2（时/日/月三区），越界判据是 `cmp r0,#2; bhi`
 *   · 比较方向相反：`time >= stTime` → findPos = mid、right = mid-1；
 *                     `time <  stTime` → left = mid+1（下界查找）
 *   · 读到的那条若 time 比 stTime 早，说明要找的还在后面，故 left 右移
 *   · 返回的是**地址**（不是 1/0），找不到返回 0
 * -------------------------------------------------------------------------- */
uint32_t fram_FindAddrByTime(uint8_t js, uint32_t stTime)   /* [复原] 源 533 */
{
    uint32_t ret = 0;                                  /* [复原] 源 534（r5 全程当返回值）*/
    uint16_t totalCnt;                                 /* [复原] 源 538 */
    uint32_t baseAddr, endAddr;                        /* [复原] 源 542 */
    uint32_t newAddr;                                  /* [复原] 源 545 */
    uint16_t capacity;                                 /* [复原] 源 546 */
    uint16_t oldestK;                                  /* [复原] 源 553 */
    int32_t  left, right;                              /* [复原] 源 555/556 */
    int32_t  findPos;                                  /* [复原] 源 557 */
    uint32_t time;                                     /* [复原] 源 564 */

    if (js > 2)                                        /* [复原] 源 535（0x06~0x08）*/
    {
        return ret;
    }
    totalCnt = hf_idx[js].HistData_Hour.count;         /* [复原] 0x0C~0x18（+12）*/
    if (totalCnt == 0)                                 /* [复原] 源 539 */
    {
        return ret;
    }
    get_hist_range(js, &baseAddr, &endAddr);           /* [复原] 源 542（内联）*/
    newAddr  = hf_idx[js].HistData_Hour.new_addr;      /* [复原] 源 545（+8）*/
    capacity = hist_capacity(baseAddr, (uint16_t)endAddr); /* [复原] 源 547 */
    oldestK  = get_oldest_k(newAddr, baseAddr, capacity, totalCnt); /* [复原] 源 553 */
    left  = 0;
    right = (int32_t)((totalCnt < capacity) ? totalCnt : capacity) - 1;
    findPos = -1;                                      /* [复原] 0x8E：mvns → -1 */
    while (left <= right)                              /* [复原] 源 559（0x98 循环头）*/
    {
        int32_t  mid = left + ((right - left) / 2);    /* [复原] 源 561 */
        uint32_t addr = logic_idx_to_addr((uint16_t)mid, oldestK, baseAddr, capacity);
        time = 0;                                      /* [复原] 源 564 */
        if (!EEPROM_Read(addr, (uint8_t *)&time, sizeof(uint32_t))) /* [复原] 源 565 */
        {
            return ret;
        }
        if (time >= stTime)                            /* [复原] 源 568 */
        {
            findPos = mid;
            right = mid - 1;
        }
        else
        {
            left = mid + 1;
        }
    }
    if (findPos == -1)                                 /* [复原] 源 579（0xEC）*/
    {
        return 0;
    }
    ret = logic_idx_to_addr((uint16_t)findPos, oldestK, baseAddr, capacity); /* [复原] 源 583 */
    return ret;
}

/* -----------------------------------------------------------------------------
 * 【20】saveEvent —— 往事件记录区追加一条事件，并把索引块/上传游标落盘（源 586，140 字节）
 *
 * DWARF：局部只有 `EventErr err`(589) 和 `uint32_t tempTime`(590)。
 *
 * 机器码实证（每步都对应一条 @行号）：
 *   @590 Modbus_GetUnixTimestamp() 取时间戳
 *   @591 看 hf_idx[3].count 是否为 0（事件区还没初始化过）
 *      == 0：@594 start_time = 时间戳；@593 new_addr = ADDR_EVENT_MONTH；
 *            @595 upLoad_f.eventRecAddr = ADDR_EVENT_MONTH；@596 eventRecCount = 0；
 *            @598 txBzw(IDX_EVENT_ADDR_BZ = 0x30) —— 给事件索引块打有效标志
 *      != 0：@601 new_addr += EVENTERR_LEN(7)
 *   @603 new_addr > 0xFDB5（= ADDR_EVENT_MONTH_END-1）时整块回绕：
 *        @605/@606/@607/@608 把 new_addr/count/eventRecAddr/eventRecCount 全部复位
 *   @610~@613 组 EventErr（eventCode + time + Crc16Table(err,5)）写 7 字节
 *   @614 new_time = 时间戳；@616 count 上限 300（`count>>2 > 74` 即 >=300）
 *   @617/@619/@622/@624 upLoad_f 的"待上传事件"计数与地址：
 *        计数到 255 就不再加，改成把 eventRecAddr 前进一条
 *   @627 重算索引块 CRC（覆盖前 14 字节）@628 写回 IDX_EVENT_ADDR(0x1F7) 16 字节
 *   @629 重算 upLoad_f 的 CRC（覆盖前 18 字节）→ 再调 Eeprom_Tx_Upload_Free()（内联）
 * -------------------------------------------------------------------------- */
bool saveEvent(uint8_t errCode)                     /* [复原] 源 586 */
{
    EventErr err;                                   /* [复原] 源 589（sp+4）*/
    uint32_t tempTime;                              /* [复原] 源 590 */

    tempTime = Modbus_GetUnixTimestamp();           /* [复原] 源 590（0x06）*/

    if (hf_idx[3].HistData_Hour.count == 0)         /* [复原] 源 591（+60）*/
    {
        hf_idx[3].HistData_Hour.start_time = tempTime;          /* [复原] 源 594（+48）*/
        hf_idx[3].HistData_Hour.new_addr   = ADDR_EVENT_MONTH;  /* [复原] 源 593（+56）*/
        upLoad_f.uofree.eventRecAddr       = ADDR_EVENT_MONTH;  /* [复原] 源 595（+14..17）*/
        upLoad_f.uofree.eventRecCount      = 0;                 /* [复原] 源 596（+13）*/
        if (!txBzw(IDX_EVENT_ADDR_BZ))              /* [复原] 源 598（txBzw 内联，0x30）*/
        {
            return false;
        }
    }
    else
    {
        hf_idx[3].HistData_Hour.new_addr += EVENTERR_LEN;       /* [复原] 源 601（+7）*/
    }

    if (hf_idx[3].HistData_Hour.new_addr > (ADDR_EVENT_MONTH_END - 1))  /* [复原] 源 603（0xFDB5）*/
    {
        hf_idx[3].HistData_Hour.new_addr   = ADDR_EVENT_MONTH;  /* [复原] 源 605 */
        hf_idx[3].HistData_Hour.count      = 0;                 /* [复原] 源 606 */
        upLoad_f.uofree.eventRecAddr       = ADDR_EVENT_MONTH;  /* [复原] 源 607 */
        upLoad_f.uofree.eventRecCount      = 0;                 /* [复原] 源 608 */
    }

    err.erd.eventCode = errCode;                    /* [复原] 源 610 */
    err.erd.time      = tempTime;                   /* [复原] 源 611 */
    err.erd.crc16     = Crc16Table((uint8_t *)&err, 5);        /* [复原] 源 612（覆盖前 5 字节）*/
    if (!EEPROM_Write(hf_idx[3].HistData_Hour.new_addr, (uint8_t *)&err, EVENTERR_LEN)) /* [复原] 源 613 */
    {
        return false;
    }

    hf_idx[3].HistData_Hour.new_time = tempTime;    /* [复原] 源 614（+52）*/
    if (hf_idx[3].HistData_Hour.count < ADDR_EVENT_MONTH_MAX)  /* [复原] 源 616（`>>2 > 74`）*/
    {
        hf_idx[3].HistData_Hour.count++;
    }
    if (upLoad_f.uofree.eventRecCount != 0xFF)      /* [复原] 源 617/619 */
    {
        upLoad_f.uofree.eventRecCount++;
    }
    else if (upLoad_f.uofree.eventRecAddr < ADDR_EVENT_MONTH_END)   /* [复原] 源 622 */
    {
        upLoad_f.uofree.eventRecAddr += EVENTERR_LEN;               /* [复原] 源 624 */
    }

    hf_idx[3].HistData_Hour.crc16 =
        Crc16Table((uint8_t *)&hf_idx[3].HistData_Hour.start_time,
                   sizeof(Hist_Data_Idx) - 2);      /* [复原] 源 627（覆盖 14 字节）*/
    if (!EEPROM_Write(IDX_EVENT_ADDR, (uint8_t *)&hf_idx[3].HistData_Hour.start_time,
                      sizeof(Hist_Data_Idx)))       /* [复原] 源 628（写 0x1F7，16 字节）*/
    {
        return false;
    }

    upLoad_f.uofree.crc16 =
        Crc16Table(upLoad_f.data, NET_UPLOAD_FREE_LEN - 2);  /* [复原] 源 629（覆盖 18 字节）*/
    return Eeprom_Tx_Upload_Free();                 /* [复原] 源 632（内联）*/
}

/* -----------------------------------------------------------------------------
 * 【21】EEPROM_FactoryReset —— 恢复出厂设置：清参数区 + 写默认值（源 740，167 字节）
 *
 * 机器码逐段实测（每段都带 @源行号）：
 *   @743 memclr4(tempData, 48)   @744 把 48 字节 0 写到 EEPROM 地址 0（IDX_START_ADDR）
 *   @745 fst 的第 46 字节清零（`strb r4,[fst,#0x2E]`）
 *   @751 memclr4(hf_idx, 64)          —— 四个历史索引块
 *   @757 memclr(monthHistoryMar, 84)  @763 memclr(upLoad_f, 20)
 *   @770 g_dev_info[7..13] = 0        @775 lostVal[0..4] = 0
 *   @780 lowFlow[0..6] = 0            @785 highFlow[0..6] = 0
 *   @790 noGasCfg[0..4] = 0           @795 memclr(upload, 13)
 *   @797 upload 的 staggerSec(u16 @+6) = 120
 *   @801 memclr(freeze, 10)
 *   @807 keycfg 的 keyData(16B @+1) = "IoTMeter20180001"   @810 keyVer = 0
 *   @814 memclr(covercfg, 11)         @819 memclr(valLeakfg, 9)
 *   @822/@823 valveCtrl[0]=0, [1]=0
 *   @830 memclr(APN+12, 59)           —— 清 apn/user/pwd + crc16
 *   @832 APN 的 apn[30] = "net.urd.uz"（拷 11 字节，含 NUL）
 *   @833 APN 的 user[20] = "user"     @834 APN 的 pwd[20] = "pass"
 *   @835 APN.apnEn = 0
 *   @838~@842 netServerCfg: ip = 47.99.210.149, port = 10002(0x2712)
 *   @843 先算 crc16 = Crc16Table(netServerCfg.data, 6) 并写 +6/+7
 *   @846 再把 ip/port 这 6 字节清零 —— ★ 原文如此（默认值就是"没有服务器"，
 *        但 CRC 是按那个出厂 IP 算的），照抄不改
 *   @857 return 0
 * -------------------------------------------------------------------------- */

/* 出厂默认的密钥 / APN 字符串（就是 .rodata 里 cp.21_11 / cp.21_16 指向的字面量） */
static const char keyDataDefault[] = "IoTMeter20180001";   /* 16 字节，无 NUL */
static const char apnDefault[]     = "net.urd.uz";         /* 10 字符 + NUL = 11 */
static const char userDefault[]    = "user";               /* 5 */
static const char passDefault[]    = "pass";               /* 5 */

bool EEPROM_FactoryReset(void)                      /* [复原] 源 740 */
{
    uint8_t tempData[48];                           /* [复原] 源 743 */

    memset(tempData, 0, sizeof(tempData));          /* [复原] 0x08~0x0C（__aeabi_memclr4）*/
    if (!EEPROM_Write(IDX_START_ADDR, tempData, sizeof(tempData)))  /* [复原] 源 744 */
    {
        return false;                               /* [复原] 0x12C */
    }
    ((uint8_t *)&fst)[46] = 0;                      /* [复原] 源 745（fst 第 46 字节，不是上面视图里的字段）*/

    memset(hf_idx, 0, sizeof(hf_idx));                          /* [复原] 源 751（64B）*/
    memset(monthHistoryMar.yearLen, 0, YEAR_MONTH_HIST_LEN);    /* [复原] 源 757（84B）*/
    memset(upLoad_f.data, 0, NET_UPLOAD_FREE_LEN);              /* [复原] 源 763（20B）*/

    memset(g_dev_info.serial_id, 0, DEVICE_ID_LEN);             /* [复原] 源 770（+7..+13）*/
    memset(lostVal.data, 0, LOST_VALVE_T_LEN);                  /* [复原] 源 775（5B）*/
    memset(lowFlow.data, 0, LOW_FLOW_CFG_LEN);                  /* [复原] 源 780（7B）*/
    memset(highFlow.data, 0, HIGH_FLOW_CFG_LEN);                /* [复原] 源 785（7B）*/
    memset(noGasCfg.data, 0, NO_GAS_CFG_LEN);                   /* [复原] 源 790（5B）*/

    memset(upload.data, 0, UPLOAD_CFG_LEN);                     /* [复原] 源 795（13B）*/
    upload.uploadCfg.staggerSec = 120;                          /* [复原] 源 797（+6 = 0x78）*/

    memset(freeze.data, 0, FREEZE_CFG_LEN);                     /* [复原] 源 801（10B）*/

    memcpy(keycfg.keyCfg.keyData, keyDataDefault, sizeof(keyDataDefault)); /* [复原] 源 807（16B）*/
    keycfg.keyCfg.keyVer = 0;                                   /* [复原] 源 810 */

    memset(covercfg.data, 0, COVER_DETECT_CFG_LEN);             /* [复原] 源 814（11B）*/
    memset(valLeakfg.data, 0, VALVE_LEAK_CFG_LEN);              /* [复原] 源 819（9B）*/

    valveCtrl.data[0] = 0;                                      /* [复原] 源 822（tcl_en）*/
    valveCtrl.data[1] = 0;                                      /* [复原] 源 823（forceOpenEn）*/

    memset(&APN.data[12], 0, 59);                               /* [复原] 源 830（+12 起 59B）*/
    memcpy(APN.apnCfg.apn,  apnDefault,  sizeof(apnDefault));   /* [复原] 源 832（11B）*/
    memcpy(APN.apnCfg.user, userDefault, sizeof(userDefault));  /* [复原] 源 833（5B）*/
    memcpy(APN.apnCfg.pwd,  passDefault, sizeof(passDefault));  /* [复原] 源 834（5B）*/
    APN.apnCfg.apnEn = 0;                                       /* [复原] 源 835 */

    netServerCfg.net.ip[0] = 47;                       /* [复原] 源 838 */
    netServerCfg.net.ip[1] = 99;                       /* [复原] 源 839 */
    netServerCfg.net.ip[2] = 210;                      /* [复原] 源 840 */
    netServerCfg.net.ip[3] = 149;                      /* [复原] 源 841 */
    netServerCfg.net.port  = 10002;                    /* [复原] 源 842（0x2712）*/
    netServerCfg.net.crc16 = Crc16Table(netServerCfg.data, 6); /* [复原] 源 843 */
    netServerCfg.data[0] = 0;                                   /* [复原] 源 846 —— 原文如此：*/
    netServerCfg.data[1] = 0;                                   /*   CRC 按出厂 IP 算完之后，   */
    netServerCfg.data[2] = 0;                                   /*   再把 ip/port 清零，默认值  */
    netServerCfg.data[3] = 0;                                   /*   就是"没有配置服务器"。     */
    netServerCfg.data[4] = 0;
    netServerCfg.data[5] = 0;

    return false;                                   /* [复原] 源 857（返回 0，不是 true！）*/
}

/* -----------------------------------------------------------------------------
 * 【22】MonthHistory_Push —— 把某个月的累积量结算进"近一年月历史"环（源 683，217 字节）
 *
 * 参数：time[2] = {年, 月}（十六进制形式，函数内部自己转 BCD）；volFlow = 当前累积量
 *
 * 机器码实证要点：
 *   · 环的槽位顺序：`idx = (writeIdx + 11) % 12` —— 编译器用
 *     `(x*0x1556)>>16` 的定点乘法实现"除以 12"，所以常量池里有个 0x1556
 *   · 同一 (年,月) 已经记录过就直接返回（比 rec->year/rec->month）
 *   · 本月用量 = volFlow - startVol（64 位减法），**借位说明倒退了，按 0 处理**
 *   · split_u64(used, 5) 取整数部分写进 rec->useVolume（小数位参数走栈 [sp,#0]=5）
 *   · 然后 startVol = volFlow、writeIdx = (writeIdx+1)%12、count 上限 12
 *   · 收尾：Crc16Table(块, 82) 写到 +82/+83，再 Eeprom_Tx_Year()（内联：
 *     txBzw(0x22) + EEPROM_Write(0xFE, 块, 84)）
 *   · 首次进入（count==0）不结算，直接建立第 0 条：startVol=volFlow、
 *     writeIdx=1、count=1、month[0]={0, 年, 月}
 * -------------------------------------------------------------------------- */
void MonthHistory_Push(const uint8_t time[2], const uint64_t volFlow)  /* [复原] 源 683 */
{
    uint8_t  yearBcd, monthBcd;                     /* [复原] 源 685/686 */
    uint8_t  idx;                                   /* [复原] 源 702 */
    uint64_t used;                                  /* [复原] 源 713 */
    SplitResult_t split;                            /* [复原] 源 718 */
    MonthData_t *rec;                               /* [复原] 源 703 */

    yearBcd  = HexToBcd_Byte(time[0]);              /* [复原] 源 685（0x0A）*/
    monthBcd = HexToBcd_Byte(time[1]);              /* [复原] 源 686（0x12）*/

    if (monthHistoryMar.YearData.count == 0)        /* [复原] 源 689（看 +81）*/
    {
        monthHistoryMar.YearData.startVol = volFlow;                  /* [复原] 源 693 */
        monthHistoryMar.YearData.writeIdx = 1;                        /* [复原] 源 694 */
        monthHistoryMar.YearData.count    = 1;                        /* [复原] 源 695 */
        monthHistoryMar.YearData.history.month[0].useVolume = 0;      /* [复原] 源 692 */
        monthHistoryMar.YearData.history.month[0].year  = yearBcd;    /* [复原] 源 690 */
        monthHistoryMar.YearData.history.month[0].month = monthBcd;   /* [复原] 源 691 */
        monthHistoryMar.YearData.crc16 =
            Crc16Table(monthHistoryMar.yearLen, YEAR_MONTH_HIST_LEN - 2);  /* [复原] 源 696（82）*/
        Eeprom_Tx_Year();                                             /* [复原] 0x19E~0x1B4（内联）*/
        return;
    }

    idx = (uint8_t)((monthHistoryMar.YearData.writeIdx + 11) % 12);   /* [复原] 源 702 */
    rec = &monthHistoryMar.YearData.history.month[idx];               /* [复原] 源 703 */
    if (rec->year == yearBcd && rec->month == monthBcd)               /* [复原] 源 707/704 */
    {
        return;                                                       /* [复原] 0x1B8 */
    }

    used = volFlow - monthHistoryMar.YearData.startVol;               /* [复原] 源 713（64 位减法）*/
    if (volFlow < monthHistoryMar.YearData.startVol)                  /* [复原] 借位 → 0 */
    {
        used = 0;
    }
    split = split_u64(used, 5);                     /* [复原] 源 718（小数位 5 走栈）*/
    rec->useVolume = split.high;                    /* [复原] 源 721（整数部分）*/
    rec->year  = yearBcd;                           /* [复原] 源 725 */
    rec->month = monthBcd;                          /* [复原] 源 726 */

    monthHistoryMar.YearData.startVol = volFlow;                        /* [复原] 源 729 */
    monthHistoryMar.YearData.writeIdx =
        (uint8_t)((monthHistoryMar.YearData.writeIdx + 1) % 12);        /* [复原] 源 730 */
    if (monthHistoryMar.YearData.count <= 11)                           /* [复原] 源 731 */
    {
        monthHistoryMar.YearData.count++;
    }
    monthHistoryMar.YearData.crc16 =
        Crc16Table(monthHistoryMar.yearLen, YEAR_MONTH_HIST_LEN - 2);   /* [复原] 源 735（82）*/
    Eeprom_Tx_Year();                                                   /* [复原] 0x148~0x1B4（内联）*/
}

/* -----------------------------------------------------------------------------
 * 【23】fram_TX_hour —— 把当前累积量/流量/温度快照写一条历史记录（源 118，364 字节）
 *
 * js：0=时区 1=日区 2=月区（>2 直接返回 false）
 *
 * 机器码实证（关键处的 @源行号都在注释里）：
 *   @123 Modbus_GetUnixTimestamp() → rec.time_bcd(@129) 与后续 hf_idx.start_time/new_time
 *   @130~@137 四次 split_u64(…, 3)，全部取 .high（整数部分）：
 *        rec+4  ← fst+12 的 u64         rec+8  ← fst+0 的 u64
 *        rec+12 ← fst+20 的 u32 (u16)   rec+14 ← fst+8 的 u32 (u16)
 *   @139 rec.temp = Temp_Convert_toZs(fst[26]｜fst[27]<<8)
 *   @140 rec.press    = fst[28]｜fst[29]<<8
 *   @141 rec.meter_sta= fst[34]｜fst[35]<<8   （r7 直接 +0x22 后取 [+0]/[+1]）
 *   @142 rec.crc16 = Crc16Table(rec, 22)
 *
 *   三个区的常量（编译期全部折叠成字面量）：
 *     js=0 起始 ADDR_HIST_HOUR(0x207)  末条 ADDR_HIST_HOUR_END-24(0xCC87) 容量 2161
 *          索引区 IDX_HOUR_ADDR(471)   BZW 标记 IDX_HOUR_ADDR_BZ(42)
 *     js=1 起始 ADDR_HIST_DAY(0xCCA0)  末条 ADDR_HIST_DAY_END-24(0xDD80)   容量 181
 *          索引区 IDX_DAY_ADDR(471+16) BZW 标记 44
 *     js=2 起始 ADDR_MONTH_DAY(0xDD99) 末条 ADDR_MONTH_DAY_END-24(0xF569)  容量 255
 *          索引区 IDX_MONTH_ADDR       BZW 标记 46
 *
 *   @144 count==0 → 直接把 new_addr 置成区起始（首次写入）
 *   @176 count!=0 → new_addr += 24，超过"末条地址"就回绕到区起始
 *   @173 txBzw(该区 BZW 标记)   @206 EEPROM_Write(addr, rec, 24)
 *   @170/@209/@208 更新索引块的 start_time / new_time / new_addr，@210 count 上限
 *   @212 js==2 时额外维护 upLoad_f 的"未上传"计数与断点续传地址，并
 *        @222 重算 upLoad_f 的 CRC + @224 调 Eeprom_Tx_Upload_Free()（内联）
 *   @226 索引块自己的 CRC（覆盖 14 字节）  @227 写回 16 字节到 IDX_*_ADDR
 * -------------------------------------------------------------------------- */
bool fram_TX_hour(uint8_t js)                       /* [复原] 源 118 */
{
    FlowDataRecord_t rec;                           /* [复原] 源 126（栈 sp+44）*/
    SplitResult_t split;                            /* [复原] 源 130 */
    uint32_t now;                                   /* [复原] 源 123 */
    uint32_t addr;                                  /* [复原] 源 176 */
    uint32_t startAddr, lastAddr, idxAddr;          /* [复原] 源 176/178 */
    uint16_t capacity;                              /* [复原] 源 144 */
    uint8_t  bzwAddr;

    if (js > 2)                                     /* [复原] 源 120（0x04~0x0A）*/
    {
        return false;
    }

    now = Modbus_GetUnixTimestamp();                /* [复原] 源 123 */
    rec.time_bcd = now;                             /* [复原] 源 129 */

    split = split_u64(fst.v12, 3);
    rec.total_gas_std_h = split.high;               /* [复原] 源 130/131 */
    split = split_u64(fst.v0, 3);
    rec.total_gas_work_h = split.high;              /* [复原] 源 132/133 */
    split = split_u64(fst.v20, 3);
    rec.inst_flow_std = (uint16_t)split.high;       /* [复原] 源 134/135 */
    split = split_u64(fst.v8, 3);
    rec.inst_flow_work = (uint16_t)split.high;      /* [复原] 源 136/137 */

    rec.temp = Temp_Convert_toZs(fst.v26);          /* [复原] 源 139 */
    rec.press = fst.v28;                            /* [复原] 源 140 */
    rec.meter_sta = fst.v34;                        /* [复原] 源 141 */
    rec.crc16 = Crc16Table((uint8_t *)&rec, 22);    /* [复原] 源 142 */

    /* --- 三个区的起始 / 末条 / 容量 / 索引区 / BZW 标记 --- */
    if (js == 0)
    {
        startAddr = ADDR_HIST_HOUR;
        lastAddr  = ADDR_HIST_HOUR_END - LOG_DAILY_LEN;
        capacity  = ADDR_HIST_HOUR_MAX;
        idxAddr   = IDX_HOUR_ADDR;
        bzwAddr   = IDX_HOUR_ADDR_BZ;
    }
    else if (js == 1)
    {
        startAddr = ADDR_HIST_DAY;
        lastAddr  = ADDR_HIST_DAY_END - LOG_DAILY_LEN;
        capacity  = ADDR_HIST_DAY_MAX;
        idxAddr   = IDX_DAY_ADDR;
        bzwAddr   = IDX_HOUR_ADDR_BZ + 2;
    }
    else
    {
        startAddr = ADDR_MONTH_DAY;
        lastAddr  = ADDR_MONTH_DAY_END - LOG_DAILY_LEN;
        capacity  = ADDR_MONTH_DAY_MAX;
        idxAddr   = IDX_MONTH_ADDR;
        bzwAddr   = IDX_HOUR_ADDR_BZ + 4;
    }

    if (hf_idx[js].HistData_Hour.count == 0)        /* [复原] 源 144 */
    {
        hf_idx[js].HistData_Hour.new_addr = startAddr;          /* [复原] 源 148/153/155/160/162 */
        addr = startAddr;
    }
    else
    {
        addr = hf_idx[js].HistData_Hour.new_addr + LOG_DAILY_LEN;   /* [复原] 源 176 */
        if (addr > lastAddr)                                    /* [复原] 源 178/203 */
        {
            addr = startAddr;
        }
    }

    if (!txBzw(bzwAddr))                            /* [复原] 源 173（txBzw 内联）*/
    {
        return false;
    }
    if (!EEPROM_Write(addr, (uint8_t *)&rec, sizeof(FlowDataRecord_t))) /* [复原] 源 206 */
    {
        return false;
    }

    hf_idx[js].HistData_Hour.start_time = now;      /* [复原] 源 170 */
    hf_idx[js].HistData_Hour.new_time   = now;      /* [复原] 源 209 */
    hf_idx[js].HistData_Hour.new_addr   = addr;     /* [复原] 源 208 */
    if (hf_idx[js].HistData_Hour.count < capacity)  /* [复原] 源 210 */
    {
        hf_idx[js].HistData_Hour.count++;
    }

    if (js == 2)                                    /* [复原] 源 212 */
    {
        if (upLoad_f.uofree.unupload != 0xFF)       /* [复原] 源 214/216 */
        {
            upLoad_f.uofree.unupload++;
        }
        else
        {
            upLoad_f.uofree.addr = hf_idx[2].HistData_Hour.new_addr;   /* [复原] 源 220 */
        }
        upLoad_f.uofree.crc16 =
            Crc16Table(upLoad_f.data, NET_UPLOAD_FREE_LEN - 2);        /* [复原] 源 222（18）*/
        Eeprom_Tx_Upload_Free();                                       /* [复原] 源 224（内联）*/
    }

    hf_idx[js].HistData_Hour.crc16 =
        Crc16Table(hf_idx[js].data, sizeof(Hist_Data_Idx) - 2);        /* [复原] 源 226（14）*/
    return EEPROM_Write(idxAddr, hf_idx[js].data, sizeof(Hist_Data_Idx)); /* [复原] 源 227 */
}

/* -----------------------------------------------------------------------------
 * 【16】fram_RX_by_time_range —— 按时间范围读一条历史/冻结记录（源 353，86 字节）
 *
 * 参数：js(记录类型) / addr(输入输出地址游标) / startTime / endTime / tempFlow(输出 24 字节)
 * 机器码实证：
 *   · js==0 → 时区：起始 ADDR_HIST_HOUR(0x207)；游标低于它时复位到
 *              ADDR_HIST_HOUR_END - LOG_DAILY_LEN = 0xCC87（时区最后一条）
 *   · js==1 → 日区：起始 ADDR_HIST_DAY(0xCCA0)；复位值 0xDD80 = ADDR_HIST_DAY_END - 24
 *   · 读 24 字节 → CRC 覆盖前 22 字节 → 与 FlowData[22]/[23] 比
 *   · CRC 不符时走 errDataJs 那条"允许错一次"的路径：第一次返回 2、并把计数饱和到 1，
 *     第二次及以后返回 0。这是"最后一条可能正写到一半"的容错。
 *   · 时间戳取 time_bcd(u32 小端) 与 startTime/endTime 比：
 *       t < startTime → 0；t > endTime → 2；否则 1
 *   返回值：0=无数据/不可用，1=读到一条，2=越界结束
 * -------------------------------------------------------------------------- */
uint8_t fram_RX_by_time_range(const uint8_t js, uint32_t *addr, uint32_t startTime,
                              uint32_t endTime, FlowDataSva *tempFlow) /* [复原] 源 353 */
{
    uint8_t  ret = 0;                              /* [复原] 源 354 */
    uint32_t cur;                                  /* [复原] 源 357 */
    uint16_t crc16, stored;                        /* [复原] 源 375/376 */
    uint32_t t;                                    /* [复原] 源 387 */
    uint8_t  n;                                    /* [复原] 源 378 */

    if (addr == NULL || tempFlow == NULL)          /* [复原] 源 355 */
    {
        return 0;
    }
    cur = *addr;                                   /* [复原] 0x12 */
    if (js == 0)                                   /* [复原] 源 358/360 */
    {
        if (cur < ADDR_HIST_HOUR)
        {
            cur = ADDR_HIST_HOUR_END - LOG_DAILY_LEN;
            *addr = cur;
        }
    }
    else if (js == 1)                              /* [复原] 源 365 */
    {
        if (cur < ADDR_HIST_DAY)
        {
            cur = ADDR_HIST_DAY_END - LOG_DAILY_LEN;
            *addr = cur;
        }
    }
    if (!EEPROM_Read(cur, (uint8_t *)tempFlow, sizeof(FlowDataSva)))  /* [复原] 源 373 */
    {
        return 0;
    }
    crc16 = Crc16Table((uint8_t *)tempFlow, LOG_DAILY_LEN - 2);       /* [复原] 源 375（22）*/
    stored = (uint16_t)(tempFlow->FlowData[LOG_DAILY_LEN - 2] |
                        ((uint16_t)tempFlow->FlowData[LOG_DAILY_LEN - 1] << 8)); /* [复原] 源 376 */
    if (crc16 != stored)
    {
        n = (uint8_t)(errDataJs + 1);              /* [复原] 源 378 */
        errDataJs = (n > 1) ? 0 : n;
        return (n < 2) ? 2 : 0;                    /* [复原] 源 379 */
    }
    t = tempFlow->flow_t.time_bcd;                 /* [复原] 源 387 */
    if (t < startTime)
    {
        return 0;
    }
    if (t > endTime)
    {
        return 2;
    }
    return 1;                                      /* [复原] 源 391 */
}

/* -----------------------------------------------------------------------------
 * 待复原的 5 个函数（源行号与线索见 README 9.5 与 eep_server_bin.todo.md）
 *   118 fram_TX_hour(364 条) / 533 fram_FindAddrByTime(135 条) /
 *   586 saveEvent(140 条) / 683 MonthHistory_Push(217 条) /
 *   740 EEPROM_FactoryReset(167 条)
 * -------------------------------------------------------------------------- */
