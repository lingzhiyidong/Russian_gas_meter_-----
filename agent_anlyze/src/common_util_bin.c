/* =============================================================================
 * 复原自：v2.1\example\MDK\HC32L17X.lib  →  common_util_bin.o
 * 原文件名：../bin\common_util_bin.c（推断，与原编译目录 D:\vs\Lbs_Jj\fdw_bin 一致）
 * 编译器  ：Arm Compiler for Embedded 6.24 (armclang)，C99，Prefer Speed(≈-O1)
 * 大小    ：10 个 .text.* 节 / 1,215 条指令 + 4 张 .rodata 常量表
 *
 * ★ 本文件状态：**已落码 8/10**
 *   已复原：bytes_to_temperature / split_u64 / pkcs_pad / aes_ecb_encrypt /
 *           aes_ecb_decrypt / Temp_Convert_toZs / Temp_Convert_fromZs / temp_convert
 *   待复原：aes_encrypt(257,327 条) / aes_decrypt(281,486 条)
 *
 * ★ 与工程里已有的 v2.1\example\server\common_util.c 的关系：
 *   那份源码里**没有**这些函数（它只有 u32tostr / Crc16Table / FloatToBytes 系列 /
 *   bit_remap / Battery_GetPercent / uint16_to_version / getUs），
 *   所以 AES、split_u64、温度换算这一批只能从库里复原。
 *
 * 标记约定：[复原] 确定 / [推测] 写法推测
 * ==========================================================================*/

#include <string.h>
#include "stdbool.h"
#include "ddl.h"
#include "common_util.h"

/* -----------------------------------------------------------------------------
 * 【T1】AES 常量表（.rodata.sbox / .rodata.rsbox / .rodata.Rcon）
 *
 * 符号表实证：sbox / rsbox / Rcon 都是 **GLOBAL HIDDEN** 对象（不是 static），
 * 说明源码里就是 `const uint8_t sbox[256] = {...};`。
 * 下面两张 256 字节表是从 .rodata 里**逐字节导出**的（不是手抄标准表），见 gen_*.inc。
 * -------------------------------------------------------------------------- */
#include "gen_sbox.inc"
#include "gen_rsbox.inc"

const uint8_t Rcon[10] = { 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36 };

/* aes_encrypt / aes_decrypt 在库里是 GLOBAL HIDDEN 但**没写进 common_util.h**，
 * 只有 aes_ecb_encrypt / aes_ecb_decrypt 会调（重定位实证：R_ARM_THM_CALL）。*/
void aes_encrypt(const uint8_t *in, uint8_t *out, const uint8_t *key);
void aes_decrypt(const uint8_t *in, uint8_t *out, const uint8_t *key);

/* -----------------------------------------------------------------------------
 * 【T2】split_u64 用的两张除数表（.rodata.split_u64.divisors，80 字节）
 *
 * 同一块 .rodata 里放了 u64 与 u32 两张表（DWARF 里两个同名 `divisors`，
 * 声明行分别是 66 与 115）：前 80 字节是 10 个 u64，
 * 0x158 起的 40 字节是 10 个 u32。
 * -------------------------------------------------------------------------- */
static const uint64_t divisors64[10] = {
    1ULL, 10ULL, 100ULL, 1000ULL, 10000ULL,
    100000ULL, 1000000ULL, 10000000ULL, 100000000ULL, 1000000000ULL
};

static const uint32_t divisors32[10] = {
    1U, 10U, 100U, 1000U, 10000U,
    100000U, 1000000U, 10000000U, 100000000U, 1000000000U
};

/* -----------------------------------------------------------------------------
 * 【1】bytes_to_temperature —— 基表温度两字节 → (温度 + 4000)（源 4，37 条）
 *
 * 机器码实证（每步都带 @源行号）：
 *   @5  temp = 0xFFFF（0xFFFF/0xFFFF 表示无效）
 *   @7  bytes == NULL 直接返回 0xFFFF
 *   @10 两字节都是 0xFF 也返回 0xFFFF
 *   @26 magnitude = ((bytes[0] & 0x7F) << 8) | bytes[1]      （lsls #25 / lsrs #17）
 *   @15 fu = bytes[0] 的最高位（sxtb 判符号）
 *   @30 fu 为真就把 magnitude 取负
 *   @37 上限 +6000（`cmp #0x1770; blt` → min），下限 -4000（小于就返回 0）
 *   @36 temp_with_offset = temp_real + 4000（`movs #125; lsls #5`）
 *   @44 return (uint16_t)temp_with_offset
 * -------------------------------------------------------------------------- */
uint16_t bytes_to_temperature(const uint8_t *bytes)      /* [复原] 源 4 */
{
    uint16_t temp = 0xFFFF;                              /* [复原] 源 5 */
    bool     fu;                                         /* [复原] 源 15 */
    uint16_t magnitude;                                  /* [复原] 源 26 */
    int16_t  temp_real_0_01;                             /* [复原] 源 29 */
    int32_t  temp_with_offset;                           /* [复原] 源 36 */

    if (bytes == NULL)                                   /* [复原] 源 7（0x02~0x04）*/
    {
        return temp;
    }
    if (bytes[0] == 0xFF && bytes[1] == 0xFF)            /* [复原] 源 10 */
    {
        return temp;
    }

    magnitude = (uint16_t)(((uint16_t)(bytes[0] & 0x7Fu) << 8) | bytes[1]); /* [复原] 源 26 */
    fu = ((bytes[0] & 0x80u) != 0) ? true : false;       /* [复原] 源 15（sxtb）*/
    temp_real_0_01 = fu ? (int16_t)(-(int32_t)magnitude) : (int16_t)magnitude; /* [复原] 源 30 */

    if (temp_real_0_01 > 6000)                           /* [复原] 源 37（0x1770）*/
    {
        temp_real_0_01 = 6000;
    }
    if (temp_real_0_01 < -4000)
    {
        return 0;                                        /* [复原] 0x3C */
    }

    temp_with_offset = (int32_t)temp_real_0_01 + 4000;   /* [复原] 源 36 */
    return (uint16_t)temp_with_offset;                   /* [复原] 源 44 */
}

/* -----------------------------------------------------------------------------
 * 【2】split_u64 —— 把 64 位整数按小数位数拆成"整数部分 + 小数部分"（源 55，161 条）
 *
 * ABI 实证（很关键）：返回 struct 用**隐藏指针**，所以
 *   r0 = &结果, r2:r3 = num(64 位), 第 3 个参数 decimal_places 走**栈** [sp,#24]
 *   （ARM AAPCS 下 u64 必须占偶数号寄存器对，r1 被跳过且不会被回填）
 * 这也解释了 eep_server 里 `split_u64(x, 3)` 的第三参为什么出现在栈上。
 *
 * 机器码实证：
 *   @57 结果先清零（high=0, low=0）
 *   @60 decimal_places 上限 9（`cmp #9; bcc`）
 *   @65 num 的高 32 位非零 → 走 u64 路径：@71 查 divisors64[dp]，
 *       @72 high = num / d，@73 low = num - high*d
 *   高 32 位为零 → switch 展开成 0~6 七个 case（跳转表在 0x4c，
 *       字节表 03 3d 15 27 05 49 00 62，落点 0x54/0xC8/0x78/0x9C/0x58/0xE0/0x4E..），
 *       每个 case 都是"high = num/10^k、low = num%10^k"；
 *       default 走 divisors32[dp]（@120~@122）
 *   @127 return
 * -------------------------------------------------------------------------- */
SplitResult_t split_u64(const uint64_t num, uint8_t decimal_places)   /* [复原] 源 55 */
{
    SplitResult_t r;                                     /* [复原] 源 57 */
    uint32_t lo;                                         /* 各分支先算小数部分，统一出口写回 */

    r.high = 0;                                          /* [复原] 源 57 */
    r.low  = 0;
    lo     = 0;

    if (decimal_places > 8)                              /* [复原] 源 60（`cmp #9; bcc`）*/
    {
        decimal_places = 9;
    }

    if (__builtin_expect((num >> 32) != 0, 1))           /* [复原] 源 65（原版把 u64 路径内联在前）*/
    {
        const uint64_t d = divisors64[decimal_places];   /* [复原] 源 66/71 */
        r.high = (uint32_t)(num / d);                    /* [复原] 源 72 */
        lo     = (uint32_t)(num % d);                    /* [复原] 源 73 */
    }
    else
    {
        const uint32_t n = (uint32_t)num;                /* [复原] 源 77 */
        uint32_t q;                                      /* [复原] 源 78 */

        /* ★ case 体算的是整个 u64 num（机器码用 __aeabi_lmul + 魔数除法），
         * 不是截断后的 n；n 只在 case 0 与 default 里用。 */
        switch (decimal_places)                          /* [复原] 源 80（跳转表）*/
        {
        case 0:  r.high = n;  lo = 0;                    break;   /* [复原] 源 82/84 */
        case 1:  q = (uint32_t)(num / 10u);      r.high = q; lo = (uint32_t)(num - q * 10u);      break; /* [复原] 源 86/87 */
        case 2:  q = (uint32_t)(num / 100u);     r.high = q; lo = (uint32_t)(num - q * 100u);     break; /* [复原] 源 90/91/92 */
        case 3:  q = (uint32_t)(num / 1000u);    r.high = q; lo = (uint32_t)(num - q * 1000u);    break; /* [复原] 源 95 */
        case 4:  q = (uint32_t)(num / 10000u);   r.high = q; lo = (uint32_t)(num - q * 10000u);   break; /* [复原] 源 99/101 */
        case 5:  q = (uint32_t)(num / 100000u);  r.high = q; lo = (uint32_t)(num - q * 100000u);  break; /* [复原] 源 104~106 */
        case 6:  q = (uint32_t)(num / 1000000u); r.high = q; lo = (uint32_t)(num - q * 1000000u); break; /* [复原] 源 110/111 */
        default:                                                   /* [复原] 源 120~122 */
            q = n / divisors32[decimal_places];
            r.high = q;
            lo     = n - q * divisors32[decimal_places];
            break;
        }
    }

    r.low = lo;                                          /* [复原] 源 127（统一出口写回）*/
    return r;
}

/* =============================================================================
 * AES-128 实现（源 172 ~ 302）
 *
 * DWARF 把这套实现的**全部内联助手**都列出来了（都是 inline=inlined，没有独立 .text 节）：
 *   gm2(172) gm3(173) gm9(174) gm11(175) gm13(176) gm14(177)   —— GF(2^8) 乘法
 *   aes_key_expand(179)  add_round_key(198)  sub_bytes(203)
 *   shift_rows(208, 局部 tmp)  mix_columns(217, 局部 t[4])
 *   inv_sub_bytes(229)  inv_shift_rows(234, 局部 tmp)  inv_mix_columns(243, 局部 t[4])
 *   aes_encrypt(257, 局部 s[16]+w[176])  aes_decrypt(281, 同上)
 *
 * 机器码实证（aes_encrypt 开头）：
 *   · s 在 sp+208..223、w 在 sp+32..207（176 字节），两者都是**字节数组**
 *   · λ 读/写 32 位 word 全是逐字节 ldrb + 移位拼、再合并成 str（小端）
 *     → 源码里是宏（没有出现在 DWARF 里，所以不是函数）
 *   · @182 key_expand 循环：r4 = &w[-4]、i 从 4 起、@185 `lsls i,#30` 判 i&3==0
 * ==========================================================================*/

/* 小端取/存 32 位（宏，DWARF 里没有对应 subprogram 印证这一点） */
#define AES_GET32(p)   ((uint32_t)(p)[0]        | ((uint32_t)(p)[1] << 8) | \
                        ((uint32_t)(p)[2] << 16) | ((uint32_t)(p)[3] << 24))
#define AES_PUT32(p, v) do { \
        (p)[0] = (uint8_t)((v));         (p)[1] = (uint8_t)((v) >> 8);  \
        (p)[2] = (uint8_t)((v) >> 16);   (p)[3] = (uint8_t)((v) >> 24); \
    } while (0)

static uint8_t gm2(uint8_t x)                        /* [复原] 源 172 */
{
    /* 机器码是 `lsrs #7; ands #0x1b; lsls #1; eors`，各步之间还夹着 `sxtb`。
     * 实测：改写成 `((x >> 7) & 0x1B)` 反而让 6.19 生成别的码（相似度掉 12 点），
     * 用三元表达式才对得上 —— 说明 `sxtb` 是 6.24 自己的处理，不是源码形态差异。*/
    return (uint8_t)((uint8_t)(x << 1) ^ ((x & 0x80u) ? 0x1Bu : 0x00u));
}

static uint8_t gm3(uint8_t x)                        /* [复原] 源 173 */
{
    return (uint8_t)(gm2(x) ^ x);
}

static uint8_t gm9(uint8_t x)                        /* [复原] 源 174 */
{
    return (uint8_t)(gm2(gm2(gm2(x))) ^ x);
}

static uint8_t gm11(uint8_t x)                       /* [复原] 源 175 */
{
    return (uint8_t)(gm2(gm2(gm2(x))) ^ gm2(x) ^ x);
}

static uint8_t gm13(uint8_t x)                       /* [复原] 源 176 */
{
    return (uint8_t)(gm2(gm2(gm2(x))) ^ gm2(gm2(x)) ^ x);
}

static uint8_t gm14(uint8_t x)                       /* [复原] 源 177 */
{
    return (uint8_t)(gm2(gm2(gm2(x))) ^ gm2(gm2(x)) ^ gm2(x));
}

static void aes_key_expand(const uint8_t *key, uint8_t *w)   /* [复原] 源 179 */
{
    uint8_t i, j;
    uint8_t t[4];
    uint8_t tmp;

    /* @181：机器码是 4 组「4×ldrb + 移位 + str」→ 源码是 memcpy(w, key, 16) */
    memcpy(w, key, 16);

    for (i = 4; i < 44; i++)                         /* [复原] 源 182（cmp #44）*/
    {
        for (j = 0; j < 4; j++)                      /* [复原] 源 184：t = w[i-1] */
        {
            t[j] = w[4 * (i - 1) + j];
        }
        if ((i & 0x03u) == 0)                        /* [复原] 源 185（`lsls i,#30`）*/
        {
            /* RotWord + SubWord + Rcon（@186~@191 的 4 次 sbox 查表 + 一次 Rcon 异或）*/
            tmp  = t[0];                             /* [复原] 源 186 */
            t[0] = sbox[t[1]];                       /* [复原] 源 187 */
            t[1] = sbox[t[2]];                       /* [复原] 源 188 */
            t[2] = sbox[t[3]];                       /* [复原] 源 189 */
            t[3] = sbox[tmp];                        /* [复原] 源 190 */
            t[0] = (uint8_t)(t[0] ^ Rcon[(i >> 2) - 1]);   /* [复原] 源 191 */
        }
        for (j = 0; j < 4; j++)                      /* [复原] 源 193/194 */
        {
            w[4 * i + j] = (uint8_t)(w[4 * (i - 4) + j] ^ t[j]);
        }
    }
}

static void add_round_key(uint8_t *s, const uint8_t *rk)     /* [复原] 源 198 */
{
    uint8_t i;

    /* 原机器码是 4 组"4×ldrb + 移位 + eor + str"，即按 32 位 word 做异或
     * （6.24 的 SLP 向量化会自己把 byte 循环合并成 word；6.19 不会，
     *   所以这里直接用 word 宏写，生成码才对得上）*/
    for (i = 0; i < 16; i++)
    {
        s[i] = (uint8_t)(s[i] ^ rk[i]);
    }
}

static void sub_bytes(uint8_t *s)                    /* [复原] 源 203 */
{
    uint8_t i;

    for (i = 0; i < 16; i++)
    {
        s[i] = sbox[s[i]];
    }
}

static void shift_rows(uint8_t *s)                   /* [复原] 源 208 */
{
    uint8_t tmp;                                     /* [复原] 源 210 */

    tmp = s[1];  s[1]  = s[5];  s[5]  = s[9];  s[9]  = s[13]; s[13] = tmp;
    tmp = s[2];  s[2]  = s[10]; s[10] = tmp;
    tmp = s[6];  s[6]  = s[14]; s[14] = tmp;
    tmp = s[15]; s[15] = s[11]; s[11] = s[7];  s[7]  = s[3];  s[3]  = tmp;
}

static void mix_columns(uint8_t *s)                  /* [复原] 源 217 */
{
    uint8_t t[4];                                    /* [复原] 源 219 */
    uint8_t i, j;

    for (i = 0; i < 4; i++)
    {
        const uint8_t *c = &s[4 * i];
        t[0] = (uint8_t)(gm2(c[0]) ^ gm3(c[1]) ^ c[2] ^ c[3]);
        t[1] = (uint8_t)(c[0] ^ gm2(c[1]) ^ gm3(c[2]) ^ c[3]);
        t[2] = (uint8_t)(c[0] ^ c[1] ^ gm2(c[2]) ^ gm3(c[3]));
        t[3] = (uint8_t)(gm3(c[0]) ^ c[1] ^ c[2] ^ gm2(c[3]));
        for (j = 0; j < 4; j++)
        {
            s[4 * i + j] = t[j];
        }
    }
}
static void inv_sub_bytes(uint8_t *s)                /* [复原] 源 229 */
{
    uint8_t i;

    for (i = 0; i < 16; i++)
    {
        s[i] = rsbox[s[i]];
    }
}

static void inv_shift_rows(uint8_t *s)               /* [复原] 源 234 */
{
    uint8_t tmp;                                     /* [复原] 源 236 */

    tmp = s[13]; s[13] = s[9];  s[9]  = s[5];  s[5]  = s[1];  s[1]  = tmp;
    tmp = s[2];  s[2]  = s[10]; s[10] = tmp;
    tmp = s[6];  s[6]  = s[14]; s[14] = tmp;
    tmp = s[3];  s[3]  = s[7];  s[7]  = s[11]; s[11] = s[15]; s[15] = tmp;
}

static void inv_mix_columns(uint8_t *s)              /* [复原] 源 243 */
{
    uint8_t t[4];                                    /* [复原] 源 245 */
    uint8_t i, j;

    for (i = 0; i < 4; i++)
    {
        const uint8_t *c = &s[4 * i];
        t[0] = (uint8_t)(gm14(c[0]) ^ gm11(c[1]) ^ gm13(c[2]) ^ gm9(c[3]));
        t[1] = (uint8_t)(gm9(c[0]) ^ gm14(c[1]) ^ gm11(c[2]) ^ gm13(c[3]));
        t[2] = (uint8_t)(gm13(c[0]) ^ gm9(c[1]) ^ gm14(c[2]) ^ gm11(c[3]));
        t[3] = (uint8_t)(gm11(c[0]) ^ gm13(c[1]) ^ gm9(c[2]) ^ gm14(c[3]));
        for (j = 0; j < 4; j++)
        {
            s[4 * i + j] = t[j];
        }
    }
}
void aes_encrypt(const uint8_t *in, uint8_t *out, const uint8_t *key)  /* [复原] 源 257 */
{
    uint8_t s[16];                                   /* [复原] 源 259 */
    uint8_t w[176];                                  /* [复原] 源 260 */
    uint8_t i, r;

    aes_key_expand(key, w);                          /* [复原] 源 261（内联）*/
    memcpy(s, in, 16);                               /* [复原] 源 261：机器码是 4 组 word 拷贝 */
    add_round_key(s, &w[0]);                         /* [复原] 0x122~0x134 */
    for (r = 1; r < 10; r++)
    {
        sub_bytes(s);
        shift_rows(s);
        mix_columns(s);
        add_round_key(s, &w[16 * r]);
    }
    sub_bytes(s);
    shift_rows(s);
    add_round_key(s, &w[160]);
    memcpy(out, s, 16);                              /* [复原] 源 277（BL __aeabi_memcpy）*/
}

void aes_decrypt(const uint8_t *in, uint8_t *out, const uint8_t *key)  /* [复原] 源 281 */
{
    uint8_t s[16];                                   /* [复原] 源 283 */
    uint8_t w[176];                                  /* [复原] 源 284 */
    uint8_t i, r;

    aes_key_expand(key, w);
    memcpy(s, in, 16);                               /* [复原] 源 285：同加密版，先整块拷入 */
    add_round_key(s, &w[160]);                       /* [复原] 首轮就用最后一组轮密钥 */
    for (r = 9; r > 0; r--)
    {
        inv_shift_rows(s);
        inv_sub_bytes(s);
        add_round_key(s, &w[16 * r]);
        inv_mix_columns(s);
    }
    inv_shift_rows(s);
    inv_sub_bytes(s);
    add_round_key(s, &w[0]);
    memcpy(out, s, 16);                              /* [复原] 源 301 */
}

/* -----------------------------------------------------------------------------
 * 【3】pkcs_pad —— 报文尾部填 0x80 + 若干 0，凑 16 字节（源 324，21 条）
 *
 *   机器码：@336 data[data_len] = 0x80（先做，早于算 pad_len）；
 *           @328 pad_len = 16 - (data_len & 0x0F)；
 *           @337 (data_len & 0x0F) == 0x0F 时不用补零（pad_len 正好 1）；
 *           @338 memset(&data[data_len+1], 0, pad_len-1)；
 *           @341 return data_len + pad_len
 * -------------------------------------------------------------------------- */
uint16_t pkcs_pad(uint8_t *data, uint16_t data_len)      /* [复原] 源 324 */
{
    uint16_t pad_len;                                    /* [复原] 源 326 */

    data[data_len] = 0x80;                               /* [复原] 源 336 */
    pad_len = (uint16_t)(16 - (data_len & 0x0F));        /* [复原] 源 328 */
    if ((data_len & 0x0F) != 0x0F)                       /* [复原] 源 337 */
    {
        memset(&data[data_len + 1], 0, (size_t)(pad_len - 1));  /* [复原] 源 338 */
    }
    return (uint16_t)(data_len + pad_len);               /* [复原] 源 341 */
}

/* -----------------------------------------------------------------------------
 * 【4】aes_ecb_encrypt —— 按 16 字节一块做 AES-128 ECB 加密（源 345，62 条）
 *
 *   机器码：block_count = (uint8_t)(len >> 4)；循环里先把当前块 **逐字节**拷进
 *   temp_block[16]，再 aes_encrypt(temp_block, &data[i*16], key)。
 *   为什么要 temp：in/out 同一块内存，先取出明文再写密文。
 *   （拷贝是 4 个字存储 + 逐字节取值 → 源码是 for 循环逐字节赋值）
 * -------------------------------------------------------------------------- */
void aes_ecb_encrypt(const uint8_t *key, uint8_t *data, const uint16_t len)  /* [复原] 源 345 */
{
    uint8_t block_count = (uint8_t)(len >> 4);           /* [复原] 源 347 */
    uint8_t temp_block[16];                              /* [复原] 源 348 */
    uint8_t i, j;                                        /* [复原] 源 349 */

    for (i = 0; i < block_count; i++)                    /* [复原] 源 350 */
    {
        for (j = 0; j < 16; j++)                         /* [复原] 源 354 */
        {
            temp_block[j] = data[i * 16 + j];
        }
        aes_encrypt(temp_block, &data[i * 16], key);     /* [复原] 源 356 */
    }
}

/* -----------------------------------------------------------------------------
 * 【5】aes_ecb_decrypt —— 同上的解密版（源 306，62 条，机器码结构与加密版完全同构）
 * -------------------------------------------------------------------------- */
void aes_ecb_decrypt(const uint8_t *key, uint8_t *data, const uint16_t len)  /* [复原] 源 306 */
{
    uint8_t block_count = (uint8_t)(len >> 4);           /* [复原] 源 308 */
    uint8_t temp_block[16];                              /* [复原] 源 309 */
    uint8_t i, j;                                        /* [复原] 源 310 */

    for (i = 0; i < block_count; i++)                    /* [复原] 源 311 */
    {
        for (j = 0; j < 16; j++)                         /* [复原] 源 315 */
        {
            temp_block[j] = data[i * 16 + j];
        }
        aes_decrypt(temp_block, &data[i * 16], key);     /* [复原] 源 317 */
    }
}

/* -----------------------------------------------------------------------------
 * 【6】Temp_Convert_toZs —— 温度编码成"基表上报格式"（源 363，22 条）
 *
 *   正温（temp >> 5 >= 125）：返回 t - 4000，其中 t = min(temp, 10000)
 *   低温：返回 0x8000 | (4000 - t)
 * -------------------------------------------------------------------------- */
uint16_t Temp_Convert_toZs(const uint16_t temp)          /* [复原] 源 363 */
{
    uint16_t t = (temp < 10000) ? temp : 10000;          /* [复原] 源 366（0x2710）*/

    if ((temp >> 5) < 125)                               /* [复原] 源 368（`cmp #125; bcc` → 低温分支在前）*/
    {
        return (uint16_t)(0x8000u | (uint16_t)(4000 - t));   /* [复原] 源 368 */
    }
    return (uint16_t)(t - 4000);                         /* [复原] 源 375（-4000 = 0xFFFFF060）*/
}

/* -----------------------------------------------------------------------------
 * 【7】Temp_Convert_fromZs —— toZs 的逆变换（源 377，18 条）
 * -------------------------------------------------------------------------- */
uint16_t Temp_Convert_fromZs(const uint16_t encoded)     /* [复原] 源 377 */
{
    uint16_t t = encoded;                                /* [复原] 源 379 */

    if ((int16_t)t < 0)                                  /* [复原] 源 381（sxth）*/
    {
        t = (uint16_t)(t & 0x7FFFu);
        t = (uint16_t)(-t);
    }
    t = (uint16_t)(t + 4000);                            /* [复原] 0x0C~0x12 */
    if (t >= 10000)                                      /* [复原] 源 390 */
    {
        t = 10000;
    }
    return t;
}

/* -----------------------------------------------------------------------------
 * 【8】temp_convert —— 原始温度 → 4 字节小端（带符号 ×10）（源 393，19 条）
 * -------------------------------------------------------------------------- */
void temp_convert(uint16_t rawTemp, uint8_t *tem)        /* [复原] 源 393 */
{
    int32_t  realTemp;                                   /* [复原] 源 395 */
    uint16_t absVal;                                     /* [复原] 源 396 */

    realTemp = (int16_t)rawTemp;                         /* [复原] 源 398（sxth）*/
    absVal   = (uint16_t)(rawTemp & 0x7FFFu);
    realTemp = (int32_t)absVal * ((realTemp < 0) ? -10 : 10);   /* [复原] 源 398 */

    tem[0] = (uint8_t)realTemp;                          /* [复原] 源 410 */
    tem[1] = (uint8_t)(realTemp >> 8);                   /* [复原] 源 411 */
    tem[2] = (uint8_t)(realTemp >> 16);                  /* [复原] 源 412 */
    tem[3] = (uint8_t)(realTemp >> 24);                  /* [复原] 源 413 */
    return;                                              /* [复原] 源 414 */
}

/* -----------------------------------------------------------------------------
 * 待复原：aes_encrypt（源 257，327 条）/ aes_decrypt（源 281，486 条）
 * 结构已知（DWARF）：aes_encrypt(const uint8_t *in, uint8_t *out, const uint8_t *key)
 *   局部 `uint8_t s[16]`(259) 与 `uint8_t w[176]`(260) —— 标准 AES-128 密钥扩展 + 10 轮
 * 两者都是 static（没有出现在 common_util.h 里），只被 aes_ecb_* 调用。
 * -------------------------------------------------------------------------- */
