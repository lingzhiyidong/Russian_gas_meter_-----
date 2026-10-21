#include "valve_har.h"
#include "gpio.h"

/*==============================================================================
 * 两相四线步进电机阀门驱动（A+/A-/B+/B- 两线圈，四根线）
 *
 * 一、总体结构（与旧版直流电机一致：调用即阻塞，返回时已到位）
 *   宏名沿用旧版，内部只置“方向使能标志”：
 *     VALVE_STOP()     -> 清方向标志，两相断电（相当于旧的“两脚拉低”）
 *     VALVE_DIR1_ON()  -> 置“关阀方向”标志
 *     VALVE_DIR2_ON()  -> 置“开阀方向”标志
 *   真正的换相在 Valve_RunToEnd() 里完成，Valve_Close()/Valve_Open() 内部调用它，
 *   走满 VALVE_TOTAL_STEPS 步（约 1200ms）后自动断电并释放 IO，然后才返回。
 *
 * 二、线圈驱动
 *   A 相线圈：A+ 、A-   两脚同属一个端口，推挽驱动一个线圈
 *                        正转 = A+高 A-低；反转 = A+低 A-高；两脚都低 = 线圈断电
 *   B 相线圈：B+ 、B-   同上
 *
 * 三、步进相序（整步双四拍，每次只有一相换向 -> 转子走一个整步）
 *   拍0：+A +B      拍1：-A +B      拍2：-A -B      拍3：+A -B
 *   正序 0->1->2->3 为关阀方向，倒序 3->2->1->0 为开阀方向
 *
 * 四、每一步的 4 个 IO 怎么“同时”切换
 *   用 Gpio_SetClrPort() 写 PABSETCLR 寄存器，一次写同时完成“置位 + 清零”
 *   （高 16 位 = 置位掩码，低 16 位 = 清零掩码）
 *   -> A 相一次写、B 相一次写，共 2 次原子写即可把 4 个 IO 同时切换到位，
 *      不会有“同一线圈两脚瞬间同高”的短路中间态。
 *   （A 相在 PortC、B 相在 PortB，是两组独立寄存器，物理上至少 2 次写）
 *============================================================================*/

/*==================== 引脚定义 ====================*/
/* 旧版两线直流电机引脚（已废弃，保留对照）
// #define VALVE_IN1_PIN   GpioPin4
// #define VALVE_IN2_PIN   GpioPin3
// #define VALVE_PORT      GpioPortB
*/

/* 两相四线步进电机引脚（沿用原命名 INA1/INA2/INB1/INB2、INTA_PORT/INTB_PORT）
 * 约束：同一相的两个脚必须挂在同一个端口上，才能“一次写同时改变两脚”。
 * ！！注意：PC2 / PC3 同时被 lcd_har.c 的 App_lcdGpio() 设为模拟模式（LCD SEG 候选脚），
 *          若硬件上这两脚确实接 LCD 段码，必须在下面这一处改成其它空闲 IO。 */
#define VALVE_INA1_PIN       GpioPin3    /* VAL-A+ */
#define VALVE_INA2_PIN       GpioPin2    /* VAL-A- */
#define VALVE_INTA_PORT      GpioPortC   /* A 相端口 */

#define VALVE_INB1_PIN       GpioPin3    /* VAL-B+ */
#define VALVE_INB2_PIN       GpioPin4    /* VAL-B- */
#define VALVE_INTB_PORT      GpioPortB   /* B 相端口 */

/* 引脚号 -> 端口位掩码（HC32L 里 GpioPinN 的枚举值就是位号 N） */
#define VALVE_A_PLUS_BIT     (uint16_t)(1u << VALVE_INA1_PIN)
#define VALVE_A_MINUS_BIT    (uint16_t)(1u << VALVE_INA2_PIN)
#define VALVE_B_PLUS_BIT     (uint16_t)(1u << VALVE_INB1_PIN)
#define VALVE_B_MINUS_BIT    (uint16_t)(1u << VALVE_INB2_PIN)

/*==================== 时序参数 ====================*/
#define VALVE_MOVE_TIME_MS  1200   /* 电机总行程时间(ms) */
#define VALVE_STEP_MS          5   /* 正常步进单步间隔(ms)，越小转速越高、力矩越小 */
#define VALVE_START_STEP_MS    8   /* 起步阶段单步间隔(ms)，软启动防丢步 */
#define VALVE_RAMP_STEPS      10   /* 软启动步数 */
#define VALVE_DEADBAND_MS     50   /* 换向死区(ms)，防两组桥直通与反电动势 */

#define VALVE_TOTAL_STEPS    (VALVE_MOVE_TIME_MS / VALVE_STEP_MS)   /* 一个行程的总步数 */

/*==================== SA8833 供电/使能 ====================*/
/* SA8833 驱动器的两路使能，均在 PortD：
 *   PD3 = 升压电路使能（高有效）—— 线圈电压由它升起来
 *   PD4 = SA8833 nSleep（高 = 退出睡眠 = 使能输出）
 * 顺序：先起升压(PD3)，等电压建立，再唤醒 SA8833(PD4)；关断时反向。 */
#define VALVE_PWR_PORT       GpioPortD   /* 使能脚所在端口 */
#define VALVE_BOOST_EN_PIN   GpioPin3    /* PD3 升压电路使能 */
#define VALVE_NSLEEP_PIN     GpioPin4    /* PD4 SA8833 nSleep（高=退出睡眠=使能） */

#define VALVE_BOOST_BIT      (uint16_t)(1u << VALVE_BOOST_EN_PIN)
#define VALVE_NSLEEP_BIT     (uint16_t)(1u << VALVE_NSLEEP_PIN)

#define VALVE_BOOST_SETTLE_MS  5   /* PD3 升压建立并稳定的等待时间 */
#define VALVE_NSLEEP_SETTLE_MS 2   /* PD4 唤醒到输出有效的等待时间 */
#define VALVE_PWR_DOWN_MS      2   /* 关断时每级之间的等待 */

/*==================== 内部常量 ====================*/
/* 一相两脚的目标电平打包：bit0 = “+”端，bit1 = “-”端 */
#define VALVE_COIL_FWD   0x01u   /* +端高、-端低 */
#define VALVE_COIL_REV   0x02u   /* +端低、-端高 */
#define VALVE_COIL_OFF   0x00u   /* 两脚都低，线圈断电 */

/* 方向使能标志取值 */
#define VALVE_DIR_NONE    0      /* 空闲：不换相 */
#define VALVE_DIR_CLOSE   1      /* 关阀方向（相序正走），对应旧版 VALVE_DIR1_ON */
#define VALVE_DIR_OPEN    2      /* 开阀方向（相序倒走），对应旧版 VALVE_DIR2_ON */

/*==================== 内部状态 ====================*/
static uint8_t s_valve_phase = 0;                  /* 当前相序 0..3，跨次保持不跳拍 */
static uint8_t s_valve_dir   = VALVE_DIR_NONE;     /* 方向使能标志 */

/*==============================================================================
 * 一、线圈层：一次寄存器写同时设置同端口上的两个脚
 *   PABSETCLR：高 16 位 = 置位掩码，低 16 位 = 清零掩码
 *============================================================================*/
static void Valve_CoilApply(en_gpio_port_t port, uint16_t plusBit, uint16_t minusBit, uint8_t pat)
{
    uint16_t setMsk = 0;
    uint16_t clrMsk = 0;

    if (pat & 0x01u) { setMsk |= plusBit;  } else { clrMsk |= plusBit;  }
    if (pat & 0x02u) { setMsk |= minusBit; } else { clrMsk |= minusBit; }

    Gpio_SetClrPort(port, ((uint32_t)setMsk << 16) | (uint32_t)clrMsk);
}

#define VALVE_A_SET(pat)  Valve_CoilApply(VALVE_INTA_PORT, VALVE_A_PLUS_BIT, VALVE_A_MINUS_BIT, (pat))
#define VALVE_B_SET(pat)  Valve_CoilApply(VALVE_INTB_PORT, VALVE_B_PLUS_BIT, VALVE_B_MINUS_BIT, (pat))

/* 两相全部断电 */
static void Valve_AllOff(void)
{
    VALVE_A_SET(VALVE_COIL_OFF);
    VALVE_B_SET(VALVE_COIL_OFF);
}

/*==================== SA8833 供电控制 ====================*/
/* 使能脚初始化为推挽输出、先全部拉低（不上电），避免上电瞬间电机乱动 */
static void Valve_PwrPinsInit(void)
{
    stc_gpio_cfg_t cfg;
    DDL_ZERO_STRUCT(cfg);
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    cfg.enDir = GpioDirOut;
    cfg.enDrv = GpioDrvH;
    cfg.enPu  = GpioPuDisable;
    cfg.enPd  = GpioPdDisable;
    cfg.enOD  = GpioOdDisable;

    Gpio_Init(VALVE_PWR_PORT, VALVE_BOOST_EN_PIN, &cfg);
    Gpio_Init(VALVE_PWR_PORT, VALVE_NSLEEP_PIN, &cfg);

    Gpio_ClrIO(VALVE_PWR_PORT, VALVE_BOOST_EN_PIN);
    Gpio_ClrIO(VALVE_PWR_PORT, VALVE_NSLEEP_PIN);
}

/* 上电：先起升压、等稳定，再唤醒 SA8833 */
static void Valve_PowerOn(void)
{
    Gpio_SetIO(VALVE_PWR_PORT, VALVE_BOOST_EN_PIN);
    delay1ms(VALVE_BOOST_SETTLE_MS);

    Gpio_SetIO(VALVE_PWR_PORT, VALVE_NSLEEP_PIN);
    delay1ms(VALVE_NSLEEP_SETTLE_MS);
}

/* 下电：先让 SA8833 进睡眠、再关升压（顺序反了会有反电动势冲击） */
static void Valve_PowerOff(void)
{
    Gpio_ClrIO(VALVE_PWR_PORT, VALVE_NSLEEP_PIN);
    delay1ms(VALVE_PWR_DOWN_MS);

    Gpio_ClrIO(VALVE_PWR_PORT, VALVE_BOOST_EN_PIN);
    delay1ms(VALVE_PWR_DOWN_MS);
}

/* 输出一拍相序：整步双四拍，每次只有一相换向 */
static void Valve_OutputPhase(uint8_t phase)
{
    switch (phase & 0x03)
    {
        case 0:  VALVE_A_SET(VALVE_COIL_FWD); VALVE_B_SET(VALVE_COIL_FWD); break;  /* +A +B */
        case 1:  VALVE_A_SET(VALVE_COIL_REV); VALVE_B_SET(VALVE_COIL_FWD); break;  /* -A +B */
        case 2:  VALVE_A_SET(VALVE_COIL_REV); VALVE_B_SET(VALVE_COIL_REV); break;  /* -A -B */
        default: VALVE_A_SET(VALVE_COIL_FWD); VALVE_B_SET(VALVE_COIL_REV); break;  /* +A -B */
    }
}

/*==============================================================================
 * 二、按方向标志阻塞走完一个完整行程（约 1200ms）
 *   相序从上次停留的 s_valve_phase 继续，换向不丢步。
 *============================================================================*/
static void Valve_RunToEnd(void)
{
    uint32_t steps = VALVE_TOTAL_STEPS;

    for (uint32_t i = 0; i < steps; i++)
    {
        if (s_valve_dir == VALVE_DIR_CLOSE)
        {
            s_valve_phase = (s_valve_phase + 1) & 0x03;   /* 正序 */
        }
        else
        {
            s_valve_phase = (s_valve_phase + 3) & 0x03;   /* 倒序（等价 -1） */
        }

        Valve_OutputPhase(s_valve_phase);

        /* 前几步走慢一点，减少起步丢步/失步 */
        if (i < VALVE_RAMP_STEPS)
        {
            delay1ms(VALVE_START_STEP_MS);
        }
        else
        {
            delay1ms(VALVE_STEP_MS);
        }
    }
}

/*==================== 三、释放GPIO(高阻态) ====================*/
static void Valve_ReleaseIO(void)
{
    stc_gpio_cfg_t cfg;
    DDL_ZERO_STRUCT(cfg);
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    cfg.enDir = GpioDirIn;
    cfg.enDrv = GpioDrvL;
    cfg.enPu  = GpioPuDisable;
    cfg.enPd  = GpioPdDisable;
    cfg.enOD  = GpioOdDisable;

    Gpio_Init(VALVE_INTA_PORT, VALVE_INA1_PIN, &cfg);
    Gpio_Init(VALVE_INTA_PORT, VALVE_INA2_PIN, &cfg);
    Gpio_Init(VALVE_INTB_PORT, VALVE_INB1_PIN, &cfg);
    Gpio_Init(VALVE_INTB_PORT, VALVE_INB2_PIN, &cfg);
}

/*==================== 初始化(动作前自动调用) ====================*/
void Valve_Init(void)
{
    stc_gpio_cfg_t cfg;
    DDL_ZERO_STRUCT(cfg);
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    cfg.enDir      = GpioDirOut;
    cfg.enDrv      = GpioDrvH;       /* 高驱动能力，保证线圈电流 */
    cfg.enPu       = GpioPuDisable;
    cfg.enPd       = GpioPdDisable;
    cfg.enOD       = GpioOdDisable;
    cfg.enCtrlMode = GpioAHB;

    Gpio_Init(VALVE_INTA_PORT, VALVE_INA1_PIN, &cfg);
    Gpio_Init(VALVE_INTA_PORT, VALVE_INA2_PIN, &cfg);
    Gpio_Init(VALVE_INTB_PORT, VALVE_INB1_PIN, &cfg);
    Gpio_Init(VALVE_INTB_PORT, VALVE_INB2_PIN, &cfg);

    Valve_PwrPinsInit();   /* SA8833 使能脚先全部拉低 */
    Valve_AllOff();        /* 初始化即两相全断，避免上电瞬间乱转 */
}

/*==================== 控制宏 ====================*/
/* 旧版两线直流控制宏（已注释，保留对照）
#define VALVE_STOP() do { \
    Gpio_ClrIO(VALVE_PORT, VALVE_IN1_PIN); \
    Gpio_ClrIO(VALVE_PORT, VALVE_IN2_PIN); \
} while(0)

#define VALVE_DIR1_ON() do { \
    Gpio_SetIO(VALVE_PORT, VALVE_IN1_PIN); \
    Gpio_ClrIO(VALVE_PORT, VALVE_IN2_PIN); \
} while(0)

#define VALVE_DIR2_ON() do { \
    Gpio_ClrIO(VALVE_PORT, VALVE_IN1_PIN); \
    Gpio_SetIO(VALVE_PORT, VALVE_IN2_PIN); \
} while(0)
*/

/*==============================================================================
 * 四、沿用的三个宏名：内部只置“方向使能标志”，不直接驱动电机
 *   旧版语义 -> 新版语义
 *     VALVE_STOP()     两脚拉低          -> 清方向标志 + 两相全断
 *     VALVE_DIR1_ON()  方向1持续通电      -> 置“关阀方向”标志
 *     VALVE_DIR2_ON()  方向2持续通电      -> 置“开阀方向”标志
 *============================================================================*/
#define VALVE_STOP()      do { \
    s_valve_dir = VALVE_DIR_NONE; \
    Valve_AllOff();               \
} while (0)

#define VALVE_DIR1_ON()   do { s_valve_dir = VALVE_DIR_CLOSE; } while (0)

#define VALVE_DIR2_ON()   do { s_valve_dir = VALVE_DIR_OPEN;  } while (0)


/*==============================================================================
 * 五、对外接口：函数名与旧版完全一致
 *   内部完成整个行程后才返回（约 1200ms），与旧版直流电机的调用体验一致。
 *============================================================================*/
void Valve_Close(void)
{
    Valve_Init();                    /* 确保四脚为推挽输出 */
    delay1ms(VALVE_DEADBAND_MS);     /* 换向死区 */
    Valve_PowerOn();                 /* PD3 起升压 -> PD4 唤醒 SA8833 */
    VALVE_DIR1_ON();                 /* 置关阀方向标志 */
    Valve_RunToEnd();                /* 在这里走完整个行程（约 1200ms） */
    VALVE_STOP();                    /* 到位两相断电，靠阀体螺纹自锁 */
    Valve_PowerOff();                /* PD4 睡眠 -> PD3 关升压 */
    Valve_ReleaseIO();               /* 四脚转高阻，降低功耗 */
}

void Valve_Open(void)
{
    Valve_Init();
    delay1ms(VALVE_DEADBAND_MS);
    Valve_PowerOn();                 /* PD3 起升压 -> PD4 唤醒 SA8833 */
    VALVE_DIR2_ON();                 /* 置开阀方向标志 */
    Valve_RunToEnd();                /* 在这里走完整个行程（约 1200ms） */
    VALVE_STOP();                    /* 到位两相断电 */
    Valve_PowerOff();                /* PD4 睡眠 -> PD3 关升压 */
    Valve_ReleaseIO();
}
