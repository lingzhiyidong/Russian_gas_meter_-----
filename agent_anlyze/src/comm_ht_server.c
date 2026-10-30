/* =============================================================================
 * 复原自：v2.1\example\MDK\HC32L17X.lib  →  comm_ht_server.o
 * 原文件名：../server\comm_ht_server.c（推断，与原编译目录 D:\vs\Lbs_Jj\fdw_bin 一致）
 * 编译器  ：Arm Compiler for Embedded 6.24 (armclang)，C99，Prefer Speed(≈-O1)
 * 大小    ：45 个 .text.* 节 / 3,354 条指令 + .rodata.CmdTable_up(320B)
 *
 * ★ 本文件状态：**已落码 2/45**（Up_Command / drv_Exec_0x00C5_register_cb + 命令表）
 *   待复原：40 个 Host_Exec_0x00xx、Host_0x03_TX(582)、Host_Exec_0x0011(264)、
 *           pc_tail(87)、Up_Command 之外的全部
 *
 * ★ 与其它库成员不同的一点：这个对象里的 45 个函数符号全是 **LOCAL（static）**，
 *   只有数据对象 upCom / StdCond / WrkCond 是 GLOBAL HIDDEN。
 *
 * 标记约定：[复原] 确定 / [推测] 写法推测
 * ==========================================================================*/

#include <string.h>
#include "stdbool.h"
#include "ddl.h"
#include "comm_ht_server.h"
#include "params_data.h"      /* g_dev_info / keycfg */
#include "common_util.h"      /* pkcs_pad / aes_ecb_encrypt / Crc16Table */
#include "time_har.h"         /* GetUnixTimestamp / setRtcTime / Modbus_GetUnixTimestamp */
#include "err_server.h"       /* clearState */
#include "lcd_server.h"       /* LCD_err_Info_Set */
#include "eep_server.h"       /* Eeprom_Store */

/* pc_head / pc_tail：回包封装（帧头 0xA8 + 序列号 + mid 大端 + 补位 + AES + CRC + 0x16 帧尾）*/
static void pc_head(UpCommObj *comm);
static void pc_tail(UpCommObj *comm, const uint16_t len);
static uint8_t Host_0x03_TX(UpCommObj *comm);

/* -----------------------------------------------------------------------------
 * 【D1】本库定义的数据对象
 *
 * 符号表实证：
 *   upCom            1472 B  GLOBAL HIDDEN   （头文件里的 UpCommObj，命令码在 +0x4F1）
 *   StdCond/WrkCond     4 B  GLOBAL HIDDEN   （标况/工况换算系数，头文件里没有声明）
 *   CmdTable_up       320 B  LOCAL           （40 项 × 8 字节，见下）
 *   drv_Exec_0x00C5_cb  4 B  LOCAL           （回调指针）
 * -------------------------------------------------------------------------- */
/* FrameStruct_t fst（定义在 HC32L196_WZ_data.h / umu_data.h，但那两个头与 params_data.h
 * 的 MeterModel_e 冲突），这里按 **packed 视图**声明用到的偏移 —— 库里访问 fst 全是
 * 逐字节 ldrb，只有对齐 1 的 packed 成员才会生成那种代码（见 README 第九节）。*/
typedef struct __attribute__((packed))
{
    uint64_t v0;      /* +0  累积量 */
    uint32_t v8;      /* +8  */
    uint64_t v12;     /* +12 累积量（月历史基准用）*/
    uint32_t v20;     /* +20 瞬时量 */
    uint16_t v24;
    uint16_t v26;
    uint16_t v28;
    uint32_t v30;
    uint16_t v34;
} FstView_t;
extern FstView_t fst;

UpCommObj upCom;                                    /* [复原] 1472 B */
uint32_t  StdCond;                                  /* [复原] 标况换算系数 */
uint32_t  WrkCond;                                  /* [复原] 工况换算系数 */

/* 回调指针：真正的读取点在还没复原的 Host_Exec_0x00C5() 里，单独编本文件时
 * 它是"只写不读"，-O1 会把 store 当死代码消掉（只剩 1 条指令）。
 * 用 RECON_VERIFY 开关把指针本身标成 volatile 保住访存，等 Host_Exec_0x00C5 落码后就不需要了。*/
#ifdef RECON_VERIFY
static void (*volatile drv_Exec_0x00C5_cb)(void);    /* [复原] 源 688 */
#else
static void (*drv_Exec_0x00C5_cb)(void);             /* [复原] 源 688 */
#endif
/* 40 个命令处理函数：机器码里除 Host_Exec_0x0011 / Host_Exec_0x0001_Tx 外全是 LOCAL，签名统一为
 * `uint8_t f(UpCommObj *comm)`（Up_Command 用 `blx r1` 调用并直接 return 其 r0）。*/
static uint8_t Host_Exec_0x0001(UpCommObj *comm);
static uint8_t Host_Exec_0x0002(UpCommObj *comm);
static uint8_t Host_Exec_0x0003(UpCommObj *comm);
static uint8_t Host_Exec_0x0004(UpCommObj *comm);
static uint8_t Host_Exec_0x0005(UpCommObj *comm);
static uint8_t Host_Exec_0x0006(UpCommObj *comm);
static uint8_t Host_Exec_0x0007(UpCommObj *comm);
static uint8_t Host_Exec_0x0008(UpCommObj *comm);
static uint8_t Host_Exec_0x0009(UpCommObj *comm);
static uint8_t Host_Exec_0x000A(UpCommObj *comm);
static uint8_t Host_Exec_0x000C(UpCommObj *comm);
static uint8_t Host_Exec_0x000D(UpCommObj *comm);
static uint8_t Host_Exec_0x000E(UpCommObj *comm);
static uint8_t Host_Exec_0x000F(UpCommObj *comm);
static uint8_t Host_Exec_0x0010(UpCommObj *comm);
uint8_t Host_Exec_0x0011(UpCommObj *comm);   /* 头文件已声明为非 static */
static uint8_t Host_Exec_0x0013(UpCommObj *comm);
static uint8_t Host_Exec_0x0014(UpCommObj *comm);
static uint8_t Host_Exec_0x0015(UpCommObj *comm);
static uint8_t Host_Exec_0x0016(UpCommObj *comm);
static uint8_t Host_Exec_0x0017(UpCommObj *comm);
static uint8_t Host_Exec_0x0018(UpCommObj *comm);
/* 其余 handler 的前向声明（0x0018 的实现已移到上面，这里保留声明）*/
static uint8_t Host_Exec_0x0019(UpCommObj *comm);
static uint8_t Host_Exec_0x001A(UpCommObj *comm);
static uint8_t Host_Exec_0x001B(UpCommObj *comm);
static uint8_t Host_Exec_0x00A5(UpCommObj *comm);
static uint8_t Host_Exec_0x00C5(UpCommObj *comm);
static uint8_t Host_Exec_0x30C2(UpCommObj *comm);
static uint8_t Host_Exec_0x305C(UpCommObj *comm);
static uint8_t Host_Exec_0x00F0(UpCommObj *comm);
static uint8_t Host_Exec_0x00F1(UpCommObj *comm);
static uint8_t Host_Exec_0x00F2(UpCommObj *comm);
static uint8_t Host_Exec_0x00F3(UpCommObj *comm);
static uint8_t Host_Exec_0x00F4(UpCommObj *comm);
static uint8_t Host_Exec_0x00F5(UpCommObj *comm);
static uint8_t Host_Exec_0x00F6(UpCommObj *comm);
static uint8_t Host_Exec_0x00F7(UpCommObj *comm);
static uint8_t Host_Exec_0x00F8(UpCommObj *comm);
static uint8_t Host_Exec_0x00F9(UpCommObj *comm);
static uint8_t Host_Exec_0x00FA(UpCommObj *comm);

/* -----------------------------------------------------------------------------
 * 【T1】命令码分发表（.rodata.CmdTable_up，40 项 × 8 字节）
 *
 * ★ 这张表是**直接从对象里读出来的**：`.rodata.CmdTable_up` 的 320 字节每 8 字节
 *   一项（低字节=命令码、+4=函数指针），再用 `.rel.rodata.CmdTable_up` 的 40 条
 *   `R_ARM_ABS32` 按顺序对齐，得到下面 40 组 (命令码, handler)。
 *   注意 0x0B/0x12 没有；0x0E、0xC5、0xC2、0x5C、0xF0…、0xA5 排在表尾。
 * -------------------------------------------------------------------------- */
typedef struct
{
    uint32_t code;                    /* 命令码（机器码只读低字节：ldrb r4,[r1]）*/
    uint8_t (*fn)(UpCommObj *comm);   /* +4 处理函数（blx r1）*/
} UpCmdEntry_t;

static const UpCmdEntry_t CmdTable_up[40] = {
    { 0x01, Host_Exec_0x0001 }, { 0x02, Host_Exec_0x0002 },
    { 0x03, Host_Exec_0x0003 }, { 0x04, Host_Exec_0x0004 },
    { 0x05, Host_Exec_0x0005 }, { 0x06, Host_Exec_0x0006 },
    { 0x07, Host_Exec_0x0007 }, { 0x08, Host_Exec_0x0008 },
    { 0x09, Host_Exec_0x0009 }, { 0x0A, Host_Exec_0x000A },
    { 0x0C, Host_Exec_0x000C }, { 0x0D, Host_Exec_0x000D },
    { 0x0F, Host_Exec_0x000F }, { 0x10, Host_Exec_0x0010 },
    { 0x11, Host_Exec_0x0011 }, { 0x13, Host_Exec_0x0013 },
    { 0x14, Host_Exec_0x0014 }, { 0x15, Host_Exec_0x0015 },
    { 0x16, Host_Exec_0x0016 }, { 0x17, Host_Exec_0x0017 },
    { 0x18, Host_Exec_0x0018 }, { 0x19, Host_Exec_0x0019 },
    { 0x1A, Host_Exec_0x001A }, { 0x1B, Host_Exec_0x001B },
    { 0x0E, Host_Exec_0x000E }, { 0xC5, Host_Exec_0x00C5 },
    { 0xC2, Host_Exec_0x30C2 }, { 0x5C, Host_Exec_0x305C },
    { 0xF0, Host_Exec_0x00F0 }, { 0xF1, Host_Exec_0x00F1 },
    { 0xF2, Host_Exec_0x00F2 }, { 0xF3, Host_Exec_0x00F3 },
    { 0xF4, Host_Exec_0x00F4 }, { 0xF5, Host_Exec_0x00F5 },
    { 0xF6, Host_Exec_0x00F6 }, { 0xF7, Host_Exec_0x00F7 },
    { 0xF8, Host_Exec_0x00F8 }, { 0xF9, Host_Exec_0x00F9 },
    { 0xFA, Host_Exec_0x00FA }, { 0xA5, Host_Exec_0x00A5 },
};

/* -----------------------------------------------------------------------------
 * 【1】Up_Command —— 命令码分发的唯一入口（源 205，20 条）
 *
 *   @205 r2 = comm->cmdCode（+0x4F1）；r1 = CmdTable_up；r3 = 40
 *   @207 逐个比对 p->code；@206 未命中则 r3--、p += 8
 *   @208 命中：r1 = p->fn(+4)，`blx r1` 直接返回它的返回值
 *   @211 未命中：return 0
 * -------------------------------------------------------------------------- */
uint8_t Up_Command(UpCommObj *comm)                 /* [复原] 源 205 */
{
    const UpCmdEntry_t *p = CmdTable_up;            /* [复原] 0x02~0x06 */
    uint8_t n;

    for (n = 40; n > 0; n--)                        /* [复原] 源 206 */
    {
        if (p->code == comm->cmdCode)               /* [复原] 源 207（+0x4F1）*/
        {
            return p->fn(comm);                     /* [复原] 源 208（blx）*/
        }
        p++;
    }
    return 0;                                       /* [复原] 源 211 */
}

/* -----------------------------------------------------------------------------
 * 【2】drv_Exec_0x00C5_register_cb —— 注册"生产检测"回调（源 689，5 条）
 * -------------------------------------------------------------------------- */
void drv_Exec_0x00C5_register_cb(drv_Exec_0x00C5_t cb)   /* [复原] 源 689 */
{
    drv_Exec_0x00C5_cb = cb;
}


/* -----------------------------------------------------------------------------
 * 【3】pc_head —— 组回包帧头（源 215，内联进各 handler，机器码 20 条左右）
 *
 * 帧格式（由 pc_tail+pc_head 的机器码逐字节读出）：
 *   [0]=0xA8 帧头  [1..2]=总长(小端)  [3..9]=表号(7B)  [10]=cmd
 *   [11..14]=mid(大端)  [15]=comVer  [16]=cmdCode  [17..]=密文负载
 * -------------------------------------------------------------------------- */
static void pc_head(UpCommObj *comm)                 /* [复原] 源 215 */
{
    uint8_t j;                                       /* [复原] 源 217 */

    comm->tx_buf[0] = 0xA8;                          /* [复原] 源 218 */
    comm->tx_buf[1] = (uint8_t)(comm->tx_len);       /* [复原] 源 219 */
    comm->tx_buf[2] = (uint8_t)(comm->tx_len >> 8);  /* [复原] 源 220 */
    for (j = 0; j < 7; j++)                          /* [复原] 源 221/222 */
    {
        comm->tx_buf[3 + j] = g_dev_info.serial_id[j];
    }
    comm->tx_buf[10] = comm->cmd;                    /* [复原] 源 223 */
    comm->tx_buf[11] = (uint8_t)(comm->mid >> 24);   /* [复原] 源 224 */
    comm->tx_buf[12] = (uint8_t)(comm->mid >> 16);   /* [复原] 源 225 */
    comm->tx_buf[13] = (uint8_t)(comm->mid >> 8);    /* [复原] 源 226 */
    comm->tx_buf[14] = (uint8_t)(comm->mid);         /* [复原] 源 227 */
    comm->tx_buf[15] = comm->comVer;                 /* [复原] 源 228 */
    comm->tx_buf[16] = comm->cmdCode;                /* [复原] 源 229 */
}

/* -----------------------------------------------------------------------------
 * 【4】pc_tail —— 回包收尾：xor 校验 → pkcs 补位 → AES 加密 → 组头 → CRC16 → 帧尾
 *        （源 232，87 条）
 *
 * DWARF 局部名：jym(234) / j(235) / tempLen(240) / crc16(249)。
 * 机器码实证：
 *   @236/@237 若 len>17，把 tx_buf[17..len-1] 全异或进 jym
 *   @238      tx_buf[len] = jym（明文校验字节）
 *   @240      tempLen = pkcs_pad(&tx_buf[17], len-16)   ← 负载含上面那个校验字节
 *   @242      aes_ecb_encrypt(&keycfg.data[1], &tx_buf[17], tempLen)  ← 密钥在 keycfg+1
 *   @246      tx_len = tempLen + 20，然后 pc_head()（内联）
 *   @245      n = tempLen + 17
 *   @249~@252 crc16 = Crc16Table(tx_buf, n)；tx_buf[n]=低字节、[n+1]=高字节、[n+2]=0x16
 *   @253      返回
 * -------------------------------------------------------------------------- */
static void pc_tail(UpCommObj *comm, const uint16_t len)   /* [复原] 源 232 */
{
    uint8_t  jym = 0;                                /* [复原] 源 234 */
    uint16_t j;                                      /* [复原] 源 235 */
    uint16_t tempLen;                                /* [复原] 源 240 */
    uint16_t crc16;                                  /* [复原] 源 249 */
    uint16_t n;                                      /* 中间量 */

    if (len > 17)                                    /* [复原] 源 236 */
    {
        for (j = 0; j < (uint16_t)(len - 17); j++)   /* [复原] 源 237 */
        {
            jym = (uint8_t)(jym ^ comm->tx_buf[17 + j]);
        }
    }
    comm->tx_buf[len] = jym;                         /* [复原] 源 238 */

    tempLen = pkcs_pad(&comm->tx_buf[17], (uint16_t)(len - 16));   /* [复原] 源 240/241 */
    aes_ecb_encrypt(&keycfg.data[1], &comm->tx_buf[17], tempLen);  /* [复原] 源 242 */

    comm->tx_len = (uint16_t)(tempLen + 20);         /* [复原] 源 246 */
    pc_head(comm);                                   /* [复原] 源 218~229（内联）*/

    n = (uint16_t)(tempLen + 17);                    /* [复原] 源 245 */
    crc16 = Crc16Table(comm->tx_buf, n);             /* [复原] 源 249 */
    comm->tx_buf[n] = (uint8_t)crc16;                /* [复原] 源 250 */
    comm->tx_buf[tempLen + 18] = (uint8_t)(crc16 >> 8);  /* [复原] 源 251 */
    comm->tx_buf[tempLen + 19] = 0x16;               /* [复原] 源 252 */
}

/* 校验期保留：pc_tail 现在还没有调用者（40 个 handler 尚未复原），
 * static 函数没人引用会被整个删掉 → 加一个函数指针引用把它留下。*/
#ifdef RECON_VERIFY
void (*recon_keep_pc_tail)(UpCommObj *, uint16_t) = pc_tail;   /* 非 static 才强制保留 */
#endif

/* -----------------------------------------------------------------------------
 * 【5】Host_Exec_0x0001 —— 命令码 0x01：按 rx_buf[0] 分三路（源 974，31 条）
 *
 * 机器码实证（偏移来自编译期探针：freezeCount=0x5B3、txCnt=0x5B5、rx_buf=0x3E8）：
 *   @975 r2 = comm->rx_buf[0]
 *   @976 r2 == 1 → 直接 return 0
 *        r2 == 2 → @978 若 txCnt < 3 则 @979 txCnt++ 并 return 1；否则 txCnt = 0，return 0
 *   @982 freezeCount = upLoad_f.uofree.unupload（upLoad_f+4）
 *   @983 Host_0x03_TX(comm)   ← 重定位实证
 *   @985 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x0001(UpCommObj *comm)     /* [复原] 源 974 */
{
    uint8_t code;

    code = comm->rx_buf[0];                          /* [复原] 源 975（+0x3E8）*/
    if (code == 1)                                   /* [复原] 源 976 */
    {
        return 0;
    }
    if (code == 2)
    {
        if (comm->txCnt < 3)                         /* [复原] 源 978（+0x5B5）*/
        {
            comm->txCnt++;                           /* [复原] 源 979 */
            return 1;
        }
        comm->txCnt = 0;
        return 0;
    }
    comm->freezeCount = upLoad_f.uofree.unupload;    /* [复原] 源 982（+0x5B3）*/
    Host_0x03_TX(comm);                              /* [复原] 源 983 */
    return 1;                                        /* [复原] 源 985 */
}

/* -----------------------------------------------------------------------------
 * 【6】Host_Exec_0x0002 —— 命令码 0x02：校时（源 1001，24 条）
 *
 *   @1002 now = Modbus_GetUnixTimestamp()
 *   @1003 t   = GetUnixTimestamp(&comm->rx_buf[0])     ← 帧内带的时间
 *   @1004 diff = |t - now|（机器码是 subs + bcs 取绝对值）
 *   @1005 diff < 6 秒就不校时，直接 return 0
 *   @1007 最多试 3 次 setRtcTime(&comm->rx_buf[0])，只要有一次不返回 1 就停
 *   @1011 return 0
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x0002(UpCommObj *comm)     /* [复原] 源 1001 */
{
    uint32_t now;
    uint32_t t;
    uint32_t diff;
    uint8_t  i;

    now = Modbus_GetUnixTimestamp();                 /* [复原] 源 1002 */
    t   = GetUnixTimestamp(&comm->rx_buf[0]);        /* [复原] 源 1003 */
    diff = (t > now) ? (t - now) : (now - t);        /* [复原] 源 1004 */
    if (diff < 6)                                    /* [复原] 源 1005 */
    {
        return 0;
    }
    for (i = 0; i < 3; i++)                          /* [复原] 源 1007 */
    {
        if (setRtcTime(&comm->rx_buf[0]) != 1)
        {
            break;
        }
    }
    return 0;                                        /* [复原] 源 1011 */
}

/* -----------------------------------------------------------------------------
 * 【H1】send_ack —— 回一个 3 字节应答（源 145 ~ 151，内联进各 handler）
 *   机器码：tx_buf[17]=1、[18]=0、[19]=应答字节，然后 pc_tail(comm, 20)
 * -------------------------------------------------------------------------- */
static void send_ack(UpCommObj *comm, uint8_t c)     /* [复原] 源 145 */
{
    comm->tx_buf[17] = 1;                            /* [复原] 源 148 */
    comm->tx_buf[18] = 0;                            /* [复原] 源 149 */
    comm->tx_buf[19] = c;                            /* [复原] 源 150 */
    pc_tail(comm, 20);                               /* [复原] 源 151 */
}

/* -----------------------------------------------------------------------------
 * 【H2】Host_Exec_0x0002_TX —— "命令 0x02 的回包"（源 988 ~ 995，内联）
 *
 *   机器码实证（在 Host_Exec_0x0003 里被内联）：
 *     tx_buf[17]=1、[18]=0、[19]=0；cmdCode=2；
 *     `strh #3` 打到 +0x4F8 → comVer=3、cmd=0（两个字节合并成半字存储）
 *     pc_tail(comm, 20)
 * -------------------------------------------------------------------------- */
static void Host_Exec_0x0002_TX(UpCommObj *comm)     /* [复原] 源 988 */
{
    comm->tx_buf[17] = 1;                            /* [复原] 源 991 */
    comm->tx_buf[18] = 0;                            /* [复原] 源 992 */
    comm->tx_buf[19] = 0;                            /* [复原] 源 993 */
    comm->cmdCode = 2;                               /* [复原] 源 994 */
    comm->comVer  = 3;
    comm->cmd     = 0;
    pc_tail(comm, 20);                               /* [复原] 源 995 */
}

/* -----------------------------------------------------------------------------
 * 【7】Host_Exec_0x0003 —— 命令码 0x03（源 1015，32 条）
 *
 *   @1017 if (comm->upNetEn == 1)（+0x5B4）→ Host_0x03_TX(comm)
 *         否则 → Host_Exec_0x0002_TX(comm)（内联，见 H2）
 *   @1021 lostVal 的第 2 字节清零
 *   @1022 rrn_t.no_upload_hour（+14）清零
 *   @1023 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x0003(UpCommObj *comm)     /* [复原] 源 1015 */
{
    if (comm->upNetEn == 1)                          /* [复原] 源 1017（+0x5B4）*/
    {
        Host_0x03_TX(comm);                          /* [复原] 源 1018 */
    }
    else
    {
        Host_Exec_0x0002_TX(comm);                   /* [复原] 源 991~995（内联）*/
    }
    lostVal.data[2] = 0;                             /* [复原] 源 1021 */
    rrn_t.no_upload_hour = 0;                        /* [复原] 源 1022（+14）*/
    return 1;                                        /* [复原] 源 1023 */
}

/* -----------------------------------------------------------------------------
 * 【8】Host_Exec_0x0004 —— 命令码 0x04：强制开阀（源 342，21 条）
 *
 *   @344 valveCtrl 的 forceOpenEn(+1) = 1
 *   @345 若 valveSt.valve_state != 0x11 → @346 置 0x22（普通关阀）
 *        （机器码：`cmp #0x11; beq`，不是 0x22 时才写）
 *   然后 send_ack(comm, 0xFF)（内联）
 *   @349 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x0004(UpCommObj *comm)     /* [复原] 源 342 */
{
    valveCtrl.valveCtrl.forceOpenEn = 1;             /* [复原] 源 344 */
    if (valveSt.valveState.valve_state != 0x11)      /* [复原] 源 345 */
    {
        valveSt.valveState.valve_state = 0x22;       /* [复原] 源 346 */
    }
    send_ack(comm, 0xFF);                            /* [复原] 源 148~151（内联）*/
    return 1;                                        /* [复原] 源 349 */
}

/* -----------------------------------------------------------------------------
 * 【9】Host_Exec_0x0006 —— 命令码 0x06：撤反向流量状态 + 强制关阀（源 391，29 条）
 *
 *   @393 clearState(8)                     ← ZT1 bit8 = reverse_flow
 *   @394 若 valveSt.valve_state != 0x11 →
 *   @396     置 0x22（普通关阀）
 *   @397     LCD_err_Info_Set(1<<11)       ← 0x800，提示位
 *   @401 valveCtrl.forceOpenEn = 0
 *   @402 valveCtrl.tcl_en      = 0
 *        send_ack(comm, 0xFF)（内联 @148~@151）
 *   @405 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x0006(UpCommObj *comm)     /* [复原] 源 391 */
{
    clearState(8);                                   /* [复原] 源 393 */
    if (valveSt.valveState.valve_state != 0x11)      /* [复原] 源 394 */
    {
        valveSt.valveState.valve_state = 0x22;       /* [复原] 源 396 */
        LCD_err_Info_Set(0x800u);                    /* [复原] 源 397（1<<11）*/
    }
    valveCtrl.valveCtrl.forceOpenEn = 0;             /* [复原] 源 401 */
    valveCtrl.valveCtrl.tcl_en      = 0;             /* [复原] 源 402 */
    send_ack(comm, 0xFF);                            /* [复原] 源 148~151（内联）*/
    return 1;                                        /* [复原] 源 405 */
}

/* -----------------------------------------------------------------------------
 * 【10】Host_Exec_0x001B —— 命令码 0x1B：回一个空应答（源 815，10 条）
 *   注意行号 @823~@826 与 send_ack(145~151) 不同 → 这里是**就地展开**写的，
 *   不是调 send_ack（机器码一样，但源码是四行直写）。
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x001B(UpCommObj *comm)     /* [复原] 源 815 */
{
    comm->tx_buf[17] = 1;                            /* [复原] 源 823 */
    comm->tx_buf[18] = 0;                            /* [复原] 源 824 */
    comm->tx_buf[19] = 0;                            /* [复原] 源 825 */
    pc_tail(comm, 20);                               /* [复原] 源 826 */
    return 1;                                        /* [复原] 源 827 */
}

/* -----------------------------------------------------------------------------
 * 【H3】E2PTX_ID —— 把帧里的 7 字节表号存进 g_dev_info 并落盘（源 277 ~ 281，内联）
 *   机器码是 7 次 `g_dev_info[+7+j] = rx_buf[j]`（负偏移 -7..-1 的倒计数循环），
 *   然后 Eeprom_Store(2)。
 * -------------------------------------------------------------------------- */
static void E2PTX_ID(UpCommObj *comm)                /* [复原] 源 277 */
{
    uint8_t j;                                       /* [复原] 源 278 */

    for (j = 0; j < 7; j++)                          /* [复原] 源 279/280 */
    {
        g_dev_info.serial_id[j] = comm->rx_buf[j];
    }
    Eeprom_Store(2);                                 /* [复原] 源 281（EEPROM 项 2 = 表号）*/
}

/* -----------------------------------------------------------------------------
 * 【11】Host_Exec_0x0015 —— 命令码 0x15：校时 + 存时间（源 292，27 条）
 *   @295 setRtcTime(&comm->rx_buf[0]) 最多试 3 次（不判时间差）
 *   @298 Eeprom_Store(3)                ← 项 3 = 时间
 *        send_ack(comm, 0xFF)
 *   @300 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x0015(UpCommObj *comm)     /* [复原] 源 292 */
{
    uint8_t i;

    for (i = 0; i < 3; i++)                          /* [复原] 源 295 */
    {
        if (setRtcTime(&comm->rx_buf[0]) != 1)
        {
            break;
        }
    }
    Eeprom_Store(3);                                 /* [复原] 源 298 */
    send_ack(comm, 0xFF);                            /* [复原] 源 148~151（内联）*/
    return 1;                                        /* [复原] 源 300 */
}

/* -----------------------------------------------------------------------------
 * 【12】Host_Exec_0x0017 —— 命令码 0x17：写表号（源 284，29 条）
 *   注意顺序：**先 send_ack 再把 rx_buf 抄进 g_dev_info**（机器码就是这样排的）
 *   @285 send_ack(comm, 0xFF)
 *   @287 E2PTX_ID(comm)（内联，见 H3）
 *   @288 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x0017(UpCommObj *comm)     /* [复原] 源 284 */
{
    send_ack(comm, 0xFF);                            /* [复原] 源 285 */
    E2PTX_ID(comm);                                  /* [复原] 源 287 */
    return 1;                                        /* [复原] 源 288 */
}

/* -----------------------------------------------------------------------------
 * 【H4】E2PTX_IP —— 把帧里的 IP:端口写进 netServerCfg 并落盘（源 257 ~ 265，内联）
 *
 * 机器码实证：ip[0..3] 逐字节拷；port 是**大端**（帧里 rx_buf[4] 是高字节）；
 * 然后 Crc16Table(netServerCfg, 6) 写 +6/+7，最后 Eeprom_Store(13)。
 * -------------------------------------------------------------------------- */
static void E2PTX_IP(UpCommObj *comm)                /* [复原] 源 257 */
{
    netServerCfg.net.ip[0] = comm->rx_buf[0];        /* [复原] 源 259 */
    netServerCfg.net.ip[1] = comm->rx_buf[1];        /* [复原] 源 260 */
    netServerCfg.net.ip[2] = comm->rx_buf[2];        /* [复原] 源 261 */
    netServerCfg.net.ip[3] = comm->rx_buf[3];        /* [复原] 源 262 */
    netServerCfg.net.port  = (uint16_t)(((uint16_t)comm->rx_buf[4] << 8) |
                                        (uint16_t)comm->rx_buf[5]);   /* [复原] 源 263（大端）*/
    netServerCfg.net.crc16 = Crc16Table(netServerCfg.data, 6);         /* [复原] 源 264 */
    Eeprom_Store(13);                                /* [复原] 源 265（项 13 = 服务器 IP 配置）*/
}

/* -----------------------------------------------------------------------------
 * 【13】Host_Exec_0x0009 —— 命令码 0x09：设置服务器 IP/端口（源 268，38 条）
 *   @270 E2PTX_IP(comm)（内联，见 H4）
 *        send_ack(comm, 0xFF)
 *   @272 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x0009(UpCommObj *comm)     /* [复原] 源 268 */
{
    E2PTX_IP(comm);                                  /* [复原] 源 270 */
    send_ack(comm, 0xFF);
    return 1;                                        /* [复原] 源 272 */
}

/* -----------------------------------------------------------------------------
 * 【14】Host_Exec_0x000A —— 命令码 0x0A：设置大流量关阀阈值（源 507，38 条）
 *
 *   @509 v = *(uint16_t *)&rx_buf[0] * 1000（机器码 `ldrh` + `muls #1000`）
 *        highFlow 的前 4 字节 = v（小端）
 *   @510 highFlow[4] = rx_buf[2]        ← 使能位
 *   @511 crc16 = Crc16Table(highFlow, 5) 写 +5/+6
 *   @512 Eeprom_Store(16)               ← 项 16 = 大流量关阀配置
 *        send_ack(comm, 0xFF)
 *   @514 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x000A(UpCommObj *comm)     /* [复原] 源 507 */
{
    uint32_t v;
    uint16_t crc16;

    v = (uint32_t)(*(uint16_t *)(void *)&comm->rx_buf[0]) * 1000u;   /* [复原] 源 509 */
    highFlow.data[0] = (uint8_t)(v);                 /* [复原] 源 509 */
    highFlow.data[1] = (uint8_t)(v >> 8);
    highFlow.data[2] = (uint8_t)(v >> 16);
    highFlow.data[3] = (uint8_t)(v >> 24);
    highFlow.data[4] = comm->rx_buf[2];              /* [复原] 源 510 */
    crc16 = Crc16Table(highFlow.data, 5);            /* [复原] 源 511 */
    highFlow.data[5] = (uint8_t)crc16;
    highFlow.data[6] = (uint8_t)(crc16 >> 8);
    Eeprom_Store(16);                                /* [复原] 源 512 */
    send_ack(comm, 0xFF);
    return 1;                                        /* [复原] 源 514 */
}

/* -----------------------------------------------------------------------------
 * 【15】Host_Exec_0x000F —— 命令码 0x0F：设置失联关阀配置（源 674，35 条）
 *
 *   @676 lostVal[0] = rx_buf[0]（使能）
 *   @677 rrn_t.no_upload_hour(+14) = 0     ← 重新计时
 *   @678 lostVal[1] = rx_buf[1]（天数阈值）
 *   @679 lostVal[2] = 0（已失联天数清零）
 *   @680 crc16 = Crc16Table(lostVal, 3) 写 +3/+4
 *   @681 Eeprom_Store(9)                  ← 项 9 = 失联天数
 *        send_ack(comm, 0xFF)
 *   @683 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x000F(UpCommObj *comm)     /* [复原] 源 674 */
{
    uint16_t crc16;

    lostVal.data[0] = comm->rx_buf[0];               /* [复原] 源 676 */
    rrn_t.no_upload_hour = 0;                        /* [复原] 源 677（rrn_t+14）*/
    lostVal.data[1] = comm->rx_buf[1];               /* [复原] 源 678 */
    lostVal.data[2] = 0;                             /* [复原] 源 679 */
    crc16 = Crc16Table(lostVal.data, 3);             /* [复原] 源 680 */
    lostVal.data[3] = (uint8_t)crc16;
    lostVal.data[4] = (uint8_t)(crc16 >> 8);
    Eeprom_Store(9);                                 /* [复原] 源 681 */
    send_ack(comm, 0xFF);
    return 1;                                        /* [复原] 源 683 */
}

/* -----------------------------------------------------------------------------
 * 【16】Host_Exec_0x0010 —— 命令码 0x10：写上传错峰 + 回告不用气阈值（源 539，37 条）
 *
 *   @541 只有 rx_buf[0] == 0 才写配置：
 *   @543 staggerSec = rx_buf[1] | (rx_buf[2] << 8)（机器码：先写 +6 再写 +7）
 *   @544 crc16 = Crc16Table(upload, 11) 写 +11/+12
 *   @545 Eeprom_Store(11)                 ← 项 11 = 上传配置
 *   然后无论写没写都回 4 字节：tx_buf[17]=2、[18]=0、[19]=noGasCfg[1]、[20]=0，
 *   @552 pc_tail(comm, 21)（17+4）
 *   @553 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x0010(UpCommObj *comm)     /* [复原] 源 539 */
{
    uint16_t crc16;

    if (comm->rx_buf[0] == 0)                        /* [复原] 源 541 */
    {
        upload.uploadCfg.staggerSec =                 /* [复原] 源 542/543 */
            (uint16_t)((uint16_t)comm->rx_buf[1] | ((uint16_t)comm->rx_buf[2] << 8));
        crc16 = Crc16Table(upload.data, 11);         /* [复原] 源 544 */
        upload.data[11] = (uint8_t)crc16;
        upload.data[12] = (uint8_t)(crc16 >> 8);
        Eeprom_Store(11);                            /* [复原] 源 545 */
    }
    comm->tx_buf[17] = 2;                            /* [复原] 源 548 */
    comm->tx_buf[18] = 0;                            /* [复原] 源 549 */
    comm->tx_buf[19] = noGasCfg.data[1];             /* [复原] 源 550 */
    comm->tx_buf[20] = 0;                            /* [复原] 源 551 */
    pc_tail(comm, 21);                               /* [复原] 源 552 */
    return 1;                                        /* [复原] 源 553 */
}

/* -----------------------------------------------------------------------------
 * 【17】Host_Exec_0x0016 —— 命令码 0x16：设置小流量关阀阈值（源 832，38 条）
 *
 *   与 0x000A 同型，但阈值是 **u16 × 100**（0x000A 是 ×1000），且只写 3 字节 + [3]=0：
 *   @834 v = *(uint16_t *)&rx_buf[0] * 100；lowFlow[0..3] = v（小端，高位为 0）
 *   @835 lowFlow[4] = rx_buf[2]（使能）
 *   @836 crc16 = Crc16Table(lowFlow, 5) 写 +5/+6
 *   @837 Eeprom_Store(15)                ← 项 15 = 小流量关阀配置
 *        send_ack(comm, 0xFF)
 *   @839 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x0016(UpCommObj *comm)     /* [复原] 源 832 */
{
    uint32_t v;
    uint16_t crc16;

    v = (uint32_t)(*(uint16_t *)(void *)&comm->rx_buf[0]) * 100u;    /* [复原] 源 834 */
    lowFlow.data[0] = (uint8_t)(v);
    lowFlow.data[1] = (uint8_t)(v >> 8);
    lowFlow.data[2] = (uint8_t)(v >> 16);
    lowFlow.data[3] = 0;
    lowFlow.data[4] = comm->rx_buf[2];               /* [复原] 源 835 */
    crc16 = Crc16Table(lowFlow.data, 5);             /* [复原] 源 836 */
    lowFlow.data[5] = (uint8_t)crc16;
    lowFlow.data[6] = (uint8_t)(crc16 >> 8);
    Eeprom_Store(15);                                /* [复原] 源 837 */
    send_ack(comm, 0xFF);
    return 1;                                        /* [复原] 源 839 */
}

/* -----------------------------------------------------------------------------
 * 【18】Host_Exec_0x000E —— 命令码 0x0E：设置 AES 密钥（源 844，43 条）
 *
 *   @847/@850 keyVer = rx_buf[0]，若为 0 则取 rx_buf[1]
 *   @851/@852 keycfg[2..16]（即 keyData[1..15]）= rx_buf[3..17]（15 字节倒计数循环）
 *   @853 crc16 = Crc16Table(keycfg, 17) 写 +17/+18
 *   @854 Eeprom_Store(12)                 ← 项 12 = 密钥配置
 *        send_ack(comm, 0xFF)
 *   @856 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x000E(UpCommObj *comm)     /* [复原] 源 844 */
{
    uint8_t  i;
    uint8_t  ver;
    uint16_t crc16;

    ver = comm->rx_buf[0];                           /* [复原] 源 847 */
    if (ver == 0)                                    /* [复原] 源 850 */
    {
        ver = comm->rx_buf[1];                       /* [复原] 源 848 */
    }
    keycfg.keyCfg.keyVer = ver;
    for (i = 0; i < 15; i++)                         /* [复原] 源 851/852 */
    {
        keycfg.data[2 + i] = comm->rx_buf[3 + i];
    }
    crc16 = Crc16Table(keycfg.data, 17);             /* [复原] 源 853 */
    keycfg.data[17] = (uint8_t)crc16;
    keycfg.data[18] = (uint8_t)(crc16 >> 8);
    Eeprom_Store(12);                                /* [复原] 源 854 */
    send_ack(comm, 0xFF);
    return 1;                                        /* [复原] 源 856 */
}

/* -----------------------------------------------------------------------------
 * 【19】Host_Exec_0x0013 —— 命令码 0x13：设置"长时间不用气关阀"（源 519，41 条）
 *
 *   @521 只有 rx_buf[0] == 0 才写配置：
 *   @522 noGasCfg[1] = rx_buf[1]（天数阈值）
 *   @523 noGasCfg[0] = (rx_buf[1] != 0) ? 1 : 0   ← 机器码是 `subs/sbcs` 求 !=0
 *   @524 noGasCfg[2] = 0（已累计天数清零）
 *   @525 crc16 = Crc16Table(noGasCfg, 3) 写 +3/+4
 *   @526 Eeprom_Store(17)                 ← 项 17 = 不用气关阀配置
 *   @527 rrn_t.no_flow_hour(+12) = 0
 *   然后回 3 字节：tx_buf[17]=1、[18]=0、[19]=noGasCfg[1]，@533 pc_tail(comm, 20)
 *   @534 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x0013(UpCommObj *comm)     /* [复原] 源 519 */
{
    uint16_t crc16;

    if (comm->rx_buf[0] == 0)                        /* [复原] 源 521 */
    {
        noGasCfg.data[1] = comm->rx_buf[1];          /* [复原] 源 522 */
        noGasCfg.data[0] = (uint8_t)((comm->rx_buf[1] != 0) ? 1 : 0);   /* [复原] 源 523 */
        noGasCfg.data[2] = 0;                        /* [复原] 源 524 */
        crc16 = Crc16Table(noGasCfg.data, 3);        /* [复原] 源 525 */
        noGasCfg.data[3] = (uint8_t)crc16;
        noGasCfg.data[4] = (uint8_t)(crc16 >> 8);
        Eeprom_Store(17);                            /* [复原] 源 526 */
        rrn_t.no_flow_hour = 0;                      /* [复原] 源 527（rrn_t+12）*/
    }
    comm->tx_buf[17] = 1;                            /* [复原] 源 530 */
    comm->tx_buf[18] = 0;                            /* [复原] 源 531 */
    comm->tx_buf[19] = noGasCfg.data[1];             /* [复原] 源 532 */
    pc_tail(comm, 20);                               /* [复原] 源 533 */
    return 1;                                        /* [复原] 源 534 */
}

/* -----------------------------------------------------------------------------
 * 【20】Host_Exec_0x001A —— 命令码 0x1A：设置开盖检测配置（源 651，46 条）
 *
 *   @653 只有 rx_buf[0] == 0 才写配置：
 *   @654 covercfg[0] authFlag = rx_buf[1]
 *   @655 covercfg[1] valveFlag = rx_buf[2]
 *   @656 covercfg[2..3] authTime(u16) = rx_buf[3] / rx_buf[4]
 *   @657 covercfg[4] authEn = 1
 *   @658 crc16 = Crc16Table(covercfg, 9) 写 +9/+10
 *   @659 Eeprom_Store(24)                ← 项 24 = 开盖检测配置
 *   然后回 6 字节（tx_buf[17]=4、[18]=0、[19..22]=authFlag/valveFlag/authTime），
 *   @668 pc_tail(comm, 23)
 *   @669 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x001A(UpCommObj *comm)     /* [复原] 源 651 */
{
    uint16_t crc16;

    if (comm->rx_buf[0] == 0)                        /* [复原] 源 653 */
    {
        covercfg.data[0] = comm->rx_buf[1];          /* [复原] 源 654 */
        covercfg.data[1] = comm->rx_buf[2];          /* [复原] 源 655 */
        covercfg.data[2] = comm->rx_buf[3];          /* [复原] 源 656（authTime 低）*/
        covercfg.data[3] = comm->rx_buf[4];          /* [复原] 源 656（authTime 高）*/
        covercfg.data[4] = 1;                        /* [复原] 源 657 */
        crc16 = Crc16Table(covercfg.data, 9);        /* [复原] 源 658 */
        covercfg.data[9]  = (uint8_t)crc16;
        covercfg.data[10] = (uint8_t)(crc16 >> 8);
        Eeprom_Store(24);                            /* [复原] 源 659 */
    }
    comm->tx_buf[17] = 4;                            /* [复原] 源 662 */
    comm->tx_buf[18] = 0;                            /* [复原] 源 663 */
    comm->tx_buf[19] = covercfg.data[0];             /* [复原] 源 664 */
    comm->tx_buf[20] = covercfg.data[1];             /* [复原] 源 665 */
    comm->tx_buf[21] = covercfg.data[2];             /* [复原] 源 666 */
    comm->tx_buf[22] = covercfg.data[3];             /* [复原] 源 667 */
    pc_tail(comm, 23);                               /* [复原] 源 668 */
    return 1;                                        /* [复原] 源 669 */
}

/* -----------------------------------------------------------------------------
 * 【H5】fill_datalen —— 填帧内"数据长度"两个字节（源 155 ~ 159，内联）
 *   机器码：tx_buf[17] = len 低字节、tx_buf[18] = len 高字节
 * -------------------------------------------------------------------------- */
static void fill_datalen(UpCommObj *comm, uint16_t len)   /* [复原] 源 155 */
{
    comm->tx_buf[17] = (uint8_t)(len);               /* [复原] 源 158 */
    comm->tx_buf[18] = (uint8_t)(len >> 8);          /* [复原] 源 159 */
}

/* -----------------------------------------------------------------------------
 * 【21】Host_Exec_0x000C —— 命令码 0x0C：上报近 12 个月用量（源 410，64 条）
 *
 *   @413 先取 fst+12 的 8 字节累积量当 volFlow（低字 = fst[12..15]，高字 = fst[16..19]），
 *        调 MonthHistory_ReadLatestFirst(out[12], volFlow)（栈上 72 字节）
 *   @415/@416 tx_buf[17]=0、[18]=0（长度先占位）
 *   @417~@420 12 个月，每月 6 字节，从 tx_buf[19] 起：
 *        U32ToBytes_LE(out[i].useVolume, &tx_buf[19+6i])、[+4]=year、[+5]=month
 *   fill_datalen(comm, 72)
 *   @423 pc_tail(comm, 91)          ← 17 + 2 + 72
 *   @424 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x000C(UpCommObj *comm)     /* [复原] 源 410 */
{
    MonthData_t out[12];
    uint8_t i;

    MonthHistory_ReadLatestFirst(out, fst.v12);
                                                     /* [复原] 源 413 */
    comm->tx_buf[17] = 0;                            /* [复原] 源 415 */
    comm->tx_buf[18] = 0;                            /* [复原] 源 416 */
    for (i = 0; i < 12; i++)                         /* [复原] 源 417 */
    {
        U32ToBytes_LE(out[i].useVolume, &comm->tx_buf[19 + i * 6]);   /* [复原] 源 418 */
        comm->tx_buf[19 + i * 6 + 4] = out[i].year;                   /* [复原] 源 419 */
        comm->tx_buf[19 + i * 6 + 5] = out[i].month;                  /* [复原] 源 420 */
    }
    fill_datalen(comm, 72);                          /* [复原] 源 158/159（内联）*/
    pc_tail(comm, 91);                               /* [复原] 源 423 */
    return 1;                                        /* [复原] 源 424 */
}

/* -----------------------------------------------------------------------------
 * 【22】Host_Exec_0x0019 —— 命令码 0x19：设置泄漏报警配置（源 628，60 条）
 *
 *   @630 只有 rx_buf[0] == 0 才写配置：
 *   @631 **前置条件**：valve_state 必须是 0x33 或 0x22 才置 valLeakfg[0]=1
 *        （机器码：先 `cmp #0x33` 命中→置位；否则 `cmp #0x22`，不等就跳过）
 *   @634 valLeakfg[2] = rx_buf[1]
 *   @635/@636 valLeakfg[3..6] = (*(uint16_t *)&rx_buf[2]) * 100（24 位，[6]=0）
 *   然后回 3 字节：tx_buf[17]=3、[18]=0、[19]=valLeakfg[2]、
 *                 tx_buf[20..21] = *(uint32_t *)&valLeakfg[3] / 100
 *   @645 pc_tail(comm, 22)
 *   @646 return 1
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x0019(UpCommObj *comm)     /* [复原] 源 628 */
{
    uint32_t v;

    if (comm->rx_buf[0] == 0)                        /* [复原] 源 630 */
    {
        if (valveSt.valveState.valve_state == 0x33 ||    /* [复原] 源 631 */
            valveSt.valveState.valve_state == 0x22)
        {
            valLeakfg.data[0] = 1;                   /* [复原] 源 633 */
        }
        valLeakfg.data[2] = comm->rx_buf[1];         /* [复原] 源 634 */
        v = (uint32_t)(*(uint16_t *)(void *)&comm->rx_buf[2]) * 100u;   /* [复原] 源 636 */
        valLeakfg.data[3] = (uint8_t)(v);
        valLeakfg.data[4] = (uint8_t)(v >> 8);
        valLeakfg.data[5] = (uint8_t)(v >> 16);
        valLeakfg.data[6] = 0;                       /* [复原] 源 635 */
    }
    comm->tx_buf[17] = 3;                            /* [复原] 源 639 */
    comm->tx_buf[18] = 0;                            /* [复原] 源 640 */
    comm->tx_buf[19] = valLeakfg.data[2];            /* [复原] 源 641 */
    v = (uint32_t)valLeakfg.data[3] | ((uint32_t)valLeakfg.data[4] << 8) |
        ((uint32_t)valLeakfg.data[5] << 16) | ((uint32_t)valLeakfg.data[6] << 24);
    v = v / 100u;                                    /* [复原] 源 642（__aeabi_uidiv）*/
    comm->tx_buf[20] = (uint8_t)(v);                 /* [复原] 源 643 */
    comm->tx_buf[21] = (uint8_t)(v >> 8);            /* [复原] 源 644 */
    pc_tail(comm, 22);                               /* [复原] 源 645 */
    return 1;                                        /* [复原] 源 646 */
}

/* -----------------------------------------------------------------------------
 * 【23】Host_Exec_0x0018 —— 命令码 0x18：设置 APN（源 477，95 条）
 *
 * 帧内布局是**定长**的（每段都是"长度字节 + 固定容量缓冲"）：
 *   rx_buf[0]        apnEn
 *   rx_buf[1]        apn  有效长度（缓冲 30 字节，从 rx_buf[2] 起）
 *   rx_buf[32]       user 有效长度（缓冲 20 字节，从 rx_buf[33] 起）
 *   rx_buf[53]       pwd  有效长度（缓冲 20 字节，从 rx_buf[54] 起）
 * 机器码：先 `memset(&APN[1], 0, 70)`，再逐段"i < 长度 ? 拷贝 : 写 0"填满，
 * 然后 Crc16Table(APN, 71) 写 +71/+72，Eeprom_Store(10)，send_ack(0xFF)。
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x0018(UpCommObj *comm)     /* [复原] 源 477 */
{
    const uint8_t *p;
    uint8_t  i;
    uint8_t  n;
    uint16_t crc16;

    APN.apnCfg.apnEn = comm->rx_buf[0];              /* [复原] 源 480 */
    memset(&APN.data[1], 0, 70);                     /* [复原] 源 482 */

    /* 每段都是"长度字节 + 固定容量缓冲"；用游标指针 p，每段抄完 p -= n 回到段首，
     * 再跳过"长度字节 + 容量"（这正是机器码里 `r1 = r2 - r1` 的来历）。*/
    p = &comm->rx_buf[2];                            /* [复原] 源 480（游标初值）*/
    n = comm->rx_buf[1];                             /* [复原] 源 485 */
    for (i = 0; i < 30; i++)                         /* [复原] 源 486/487 */
    {
        APN.data[1 + i] = (uint8_t)((i < n) ? *p++ : 0);
    }
    p -= n;
    n = p[30];                                       /* [复原] 源 489 */
    p += 31;
    for (i = 0; i < 20; i++)                         /* [复原] 源 491/492 */
    {
        APN.data[31 + i] = (uint8_t)((i < n) ? *p++ : 0);
    }
    p -= n;
    n = p[20];                                       /* [复原] 源 494 */
    p += 21;
    for (i = 0; i < 20; i++)                         /* [复原] 源 496/497 */
    {
        APN.data[51 + i] = (uint8_t)((i < n) ? *p++ : 0);
    }

    crc16 = Crc16Table(APN.data, 71);                /* [复原] 源 499 */
    APN.data[71] = (uint8_t)crc16;
    APN.data[72] = (uint8_t)(crc16 >> 8);
    Eeprom_Store(10);                                /* [复原] 源 500（项 10 = APN）*/
    send_ack(comm, 0xFF);
    return 1;                                        /* [复原] 源 502 */
}

/* -----------------------------------------------------------------------------
 * 【24】Host_Exec_0x000D —— 命令码 0x0D：一次回全部配置（源 305，89 条）
 *
 * 应答负载从 tx_buf[19] 起共 **27 字节**（fill_datalen(comm, 27)、pc_tail(comm, 46)）：
 *   19 noGasCfg[1]        不用气天数阈值
 *   20 lostVal[0]         失联使能
 *   21 lostVal[1]         失联天数阈值
 *   22 highFlow[4]        大流量使能
 *   23..24 upload[6..7]   staggerSec（u16 小端）
 *   25..26 highFlow[0..3] / 1000（u16 小端，机器码是 __aeabi_uidiv）
 *   27 freeze[0]          冻结类型
 *   28..31 freeze[1..4]
 *   32..36 upload[0..4]   uploadMode / uploadTime[3] / uploadInterval 低字节
 *   37 g_dev_info.model
 *   38..39 g_dev_info.sw_ver（**高字节在前**）
 *   40..45 getTime(&tx_buf[40])  6 字节 BCD 时间
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x000D(UpCommObj *comm)     /* [复原] 源 305 */
{
    uint32_t v;

    comm->tx_buf[17] = 0;                            /* [复原] 源 308 */
    comm->tx_buf[18] = 0;                            /* [复原] 源 309 */
    comm->tx_buf[19] = noGasCfg.data[1];             /* [复原] 源 311 */
    comm->tx_buf[20] = lostVal.data[0];              /* [复原] 源 312 */
    comm->tx_buf[21] = lostVal.data[1];              /* [复原] 源 313 */
    comm->tx_buf[22] = highFlow.data[4];             /* [复原] 源 314 */
    comm->tx_buf[23] = upload.data[6];               /* [复原] 源 315 */
    comm->tx_buf[24] = upload.data[7];
    v = (uint32_t)highFlow.data[0] | ((uint32_t)highFlow.data[1] << 8) |
        ((uint32_t)highFlow.data[2] << 16) | ((uint32_t)highFlow.data[3] << 24);
    v = v / 1000u;                                   /* [复原] 源 317（__aeabi_uidiv）*/
    comm->tx_buf[25] = (uint8_t)(v);                 /* [复原] 源 318 */
    comm->tx_buf[26] = (uint8_t)(v >> 8);            /* [复原] 源 319 */
    comm->tx_buf[27] = freeze.data[0];               /* [复原] 源 320/321 */
    comm->tx_buf[28] = freeze.data[1];
    comm->tx_buf[29] = freeze.data[2];               /* [复原] 源 322 */
    comm->tx_buf[30] = freeze.data[3];               /* [复原] 源 323 */
    comm->tx_buf[31] = freeze.data[4];               /* [复原] 源 324 */
    comm->tx_buf[32] = upload.data[0];               /* [复原] 源 325 */
    comm->tx_buf[33] = upload.data[1];               /* [复原] 源 326 */
    comm->tx_buf[34] = upload.data[2];               /* [复原] 源 327 */
    comm->tx_buf[35] = upload.data[3];               /* [复原] 源 328 */
    comm->tx_buf[36] = upload.data[4];               /* [复原] 源 329 */
    comm->tx_buf[37] = g_dev_info.model;             /* [复原] 源 330 */
    comm->tx_buf[38] = (uint8_t)(g_dev_info.sw_ver >> 8);   /* [复原] 源 331（高字节在前）*/
    comm->tx_buf[39] = (uint8_t)(g_dev_info.sw_ver);        /* [复原] 源 332 */
    getTime(&comm->tx_buf[40]);                      /* [复原] 源 333 */
    fill_datalen(comm, 27);                          /* [复原] 源 158/159（内联）*/
    pc_tail(comm, 46);                               /* [复原] 源 336 */
    return 1;                                        /* [复原] 源 337 */
}
/* -----------------------------------------------------------------------------
 * 【占位】尚未复原的函数骨架（每复原一个就把对应桩删掉、真实现写在上面）
 * -------------------------------------------------------------------------- */
static uint8_t Host_Exec_0x0005(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x0007(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x0008(UpCommObj *comm) { (void)comm; return 0; }
uint8_t Host_Exec_0x0011(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x0014(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x00A5(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x00C5(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x30C2(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x305C(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x00F0(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x00F1(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x00F2(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x00F3(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x00F4(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x00F5(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x00F6(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x00F7(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x00F8(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x00F9(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_Exec_0x00FA(UpCommObj *comm) { (void)comm; return 0; }
uint8_t Host_Exec_0x0001_Tx(UpCommObj *comm) { (void)comm; return 0; }
static uint8_t Host_0x03_TX(UpCommObj *comm) { (void)comm; return 0; }
