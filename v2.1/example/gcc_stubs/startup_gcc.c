/* ===========================================================================
 * startup_gcc.c —— arm-none-eabi-gcc / EIDE 构建用的启动文件
 * ---------------------------------------------------------------------------
 * 为什么需要它：
 *   工程里 MDK/startup_hc32l17x.s 是 armasm 语法，GCC 的 as 无法汇编；
 *   IAR 那份也是 IAR 语法。没有启动文件时，链接出来的镜像在 0x00000000
 *   处没有向量表（第一拍就是函数代码），芯片上电会加载到垃圾 SP/PC，
 *   立即进入 HardFault 死锁。
 *
 * 本文件提供：
 *   1) 放在 .isr_vector 段（链接脚本已用 KEEP 固定到 0x00000000）的向量表；
 *      入口函数直接引用 interrupts_hc32l17x.c 里已有的 XXX_IRQHandler。
 *   2) Reset_Handler：拷贝 .data、清零 .bss、调用 SystemInit()、进入 main()。
 *
 * ！！仅供 EIDE/GCC 构建使用；Keil 工程不引用本文件。
 * ！！由于 gcc_stubs.c 里的功能是空桩，本镜像可用于台架调试（如按键开关阀、
 *    波形验证），但故障判定/参数存取/上报等业务不完整，不是量产固件。
 * ===========================================================================*/

#include <stdint.h>

/* ---- 链接脚本中定义的符号（见 .eide/hc32l176kata.lds） ---- */
extern uint32_t _estack;      /* 栈顶 */
extern uint32_t _sidata;      /* .data 在 Flash 中的加载地址 */
extern uint32_t _sdata;       /* .data 在 RAM 中的起始 */
extern uint32_t _edata;       /* .data 在 RAM 中的结束 */
extern uint32_t _sbss;        /* .bss 起始 */
extern uint32_t _ebss;        /* .bss 结束 */

extern int  main(void);
extern void SystemInit(void);

/* ---- 中断向量入口：全部定义在 interrupts_hc32l17x.c ---- */
extern void HardFault_Handler(void);
extern void SysTick_Handler(void);

extern void PORTA_IRQHandler(void);
extern void PORTB_IRQHandler(void);
extern void PORTC_E_IRQHandler(void);
extern void PORTD_F_IRQHandler(void);
extern void DMAC_IRQHandler(void);
extern void TIM3_IRQHandler(void);
extern void UART0_2_IRQHandler(void);
extern void UART1_3_IRQHandler(void);
extern void LPUART0_IRQHandler(void);
extern void LPUART1_IRQHandler(void);
extern void SPI0_IRQHandler(void);
extern void SPI1_IRQHandler(void);
extern void I2C0_IRQHandler(void);
extern void I2C1_IRQHandler(void);
extern void TIM0_IRQHandler(void);
extern void TIM1_IRQHandler(void);
extern void TIM2_IRQHandler(void);
extern void LPTIM0_1_IRQHandler(void);
extern void TIM4_IRQHandler(void);
extern void TIM5_IRQHandler(void);
extern void TIM6_IRQHandler(void);
extern void PCA_IRQHandler(void);
extern void WDT_IRQHandler(void);
extern void RTC_IRQHandler(void);
extern void ADC_DAC_IRQHandler(void);
extern void PCNT_IRQHandler(void);
extern void VC0_IRQHandler(void);
extern void VC1_2_IRQHandler(void);
extern void LVD_IRQHandler(void);
extern void LCD_IRQHandler(void);
extern void FLASH_RAM_IRQHandler(void);
extern void CLKTRIM_IRQHandler(void);

typedef void (*vector_t)(void);

void Default_Handler(void);

extern void Reset_Handler(void);

/* ---- 向量表：Cortex-M0 布局，IRQ0 位于第 16 个字（偏移 0x40） ---- */
__attribute__((section(".isr_vector"), used))
const vector_t g_vectors[] =
{
    (vector_t)&_estack,             /* 0x00 初始栈顶 */
    Reset_Handler,                  /* 0x04 复位 */
    Default_Handler,                /* 0x08 NMI */
    HardFault_Handler,              /* 0x0C HardFault */
    0, 0, 0, 0, 0, 0, 0,            /* 0x10 ~ 0x28 保留 */
    0,                              /* 0x2C SVCall（未使用） */
    0, 0,                           /* 0x30 ~ 0x34 保留 */
    0,                              /* 0x38 PendSV（未使用） */
    SysTick_Handler,                /* 0x3C SysTick */
    /* ---- IRQ0 ~ IRQ31，顺序严格按 hc32l17x.h 的 IRQn_Type ---- */
    PORTA_IRQHandler,               /* IRQ0  */
    PORTB_IRQHandler,               /* IRQ1  */
    PORTC_E_IRQHandler,             /* IRQ2  */
    PORTD_F_IRQHandler,             /* IRQ3  */
    DMAC_IRQHandler,                /* IRQ4  */
    TIM3_IRQHandler,                /* IRQ5  */
    UART0_2_IRQHandler,             /* IRQ6  */
    UART1_3_IRQHandler,             /* IRQ7  */
    LPUART0_IRQHandler,             /* IRQ8  */
    LPUART1_IRQHandler,             /* IRQ9  */
    SPI0_IRQHandler,                /* IRQ10 */
    SPI1_IRQHandler,                /* IRQ11 */
    I2C0_IRQHandler,                /* IRQ12 */
    I2C1_IRQHandler,                /* IRQ13 */
    TIM0_IRQHandler,                /* IRQ14 */
    TIM1_IRQHandler,                /* IRQ15 */
    TIM2_IRQHandler,                /* IRQ16 */
    LPTIM0_1_IRQHandler,            /* IRQ17 */
    TIM4_IRQHandler,                /* IRQ18 */
    TIM5_IRQHandler,                /* IRQ19 */
    TIM6_IRQHandler,                /* IRQ20 */
    PCA_IRQHandler,                 /* IRQ21 */
    WDT_IRQHandler,                 /* IRQ22 */
    RTC_IRQHandler,                 /* IRQ23 */
    ADC_DAC_IRQHandler,             /* IRQ24 */
    PCNT_IRQHandler,                /* IRQ25 */
    VC0_IRQHandler,                 /* IRQ26 */
    VC1_2_IRQHandler,               /* IRQ27 */
    LVD_IRQHandler,                 /* IRQ28 */
    LCD_IRQHandler,                 /* IRQ29 */
    FLASH_RAM_IRQHandler,           /* IRQ30 */
    CLKTRIM_IRQHandler              /* IRQ31 */
};

void Default_Handler(void)
{
    while (1)
    {
        /* 未预期的中断 */
    }
}

/* ---- 复位处理：初始化 RAM 后进入 main() ---- */
void Reset_Handler(void)
{
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;

    /* 1. 把 .data 从 Flash 拷贝到 RAM */
    while (dst < &_edata)
    {
        *dst++ = *src++;
    }

    /* 2. 清零 .bss */
    for (dst = &_sbss; dst < &_ebss; )
    {
        *dst++ = 0u;
    }

    /* 3. 芯片级初始化（时钟 trim、SystemCoreClock 等） */
    SystemInit();

    /* 4. 进入应用 */
    (void)main();

    while (1)
    {
        /* main 不应返回 */
    }
}
