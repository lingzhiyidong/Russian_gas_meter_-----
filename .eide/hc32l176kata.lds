/* ===========================================================================
 * hc32l176kata.lds —— HC32L176KATA (Flash 128KB / RAM 16KB) GNU ld 链接脚本
 * ---------------------------------------------------------------------------
 * ！！用途限定：仅供 EIDE + arm-none-eabi-gcc 做「编译 + 链接」静态检查使用。
 *
 *   1) 本工程没有 GCC 版启动文件（MDK/startup_hc32l17x.s 是 armasm 语法，
 *      GCC 的 as 无法汇编），所以 .isr_vector 段当前为空，
 *      **这里链接出来的 elf/hex 不能烧录运行**。
 *   2) 缺失的模块（err_server.c / host_pc_ht_server.c / eep_server.c 后半部分
 *      等）未提供实现，靠 --unresolved-symbols=ignore-all 跳过未定义符号检查，
 *      因此镜像也不具备完整功能。
 *   3) 正式固件请继续用 Keil 工程 v2.1/example/MDK/HC32L17X.uvprojx 构建。
 *
 * 存储器布局取自 Keil 的 HC32L17X.sct：
 *   LR_IROM1 0x00000000 0x00020000   (128KB Flash)
 *   RW_IRAM1 0x20000000 0x00004000   (16KB  RAM)
 * ===========================================================================*/

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = 128K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 16K
}

/* 入口为 GCC 启动文件里的 Reset_Handler（v2.1/example/gcc_stubs/startup_gcc.c） */
ENTRY(Reset_Handler)

SECTIONS
{
    .text :
    {
        KEEP(*(.isr_vector))        /* 将来补上 GCC 启动文件时，向量表自动落在 0x0 */
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    .ARM.exidx :
    {
        *(.ARM.exidx*)
        . = ALIGN(4);
    } > FLASH

    _sidata = LOADADDR(.data);

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    /* newlib / libgcc 常用符号 */
    end          = _ebss;
    __bss_start__ = _sbss;
    __bss_end__   = _ebss;
    _estack       = ORIGIN(RAM) + LENGTH(RAM);
    __StackTop    = ORIGIN(RAM) + LENGTH(RAM);
}
