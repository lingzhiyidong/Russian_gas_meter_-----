#include "valve_har.h"
#include "gpio.h"
/*==================== 引脚定义 ====================*/
#define VALVE_IN1_PIN   GpioPin4   /* VAL-C */
#define VALVE_IN2_PIN   GpioPin3   /* VAL-O */
#define VALVE_PORT      GpioPortB

#define VALVE_MOVE_TIME_MS  1200   /* 电机行程时间 */
#define VALVE_DEADBAND_MS   50     /* 换向死区 */

/*==================== 控制宏 ====================*/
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

/*==================== 初始化(上电调用一次) ====================*/
void Valve_Init(void)
{
    stc_gpio_cfg_t cfg;
    DDL_ZERO_STRUCT(cfg);
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    cfg.enDir     = GpioDirOut;
    cfg.enDrv     = GpioDrvH;       /* 高驱动能力 */
    cfg.enPu      = GpioPuDisable;
    cfg.enPd      = GpioPdDisable;
    cfg.enOD      = GpioOdDisable;
    cfg.enCtrlMode = GpioAHB;

    Gpio_Init(VALVE_PORT, VALVE_IN1_PIN, &cfg);
    Gpio_Init(VALVE_PORT, VALVE_IN2_PIN, &cfg);

    VALVE_STOP();   /* 初始化即停止 */
}

/*==================== 释放GPIO(高阻态) ====================*/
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

    Gpio_Init(VALVE_PORT, VALVE_IN1_PIN, &cfg);
    Gpio_Init(VALVE_PORT, VALVE_IN2_PIN, &cfg);
}

/*==================== 关阀 ====================*/
void Valve_Close(void)
{
    Valve_Init();           /* 确保输出模式 */
    delay1ms(VALVE_DEADBAND_MS);
    VALVE_DIR1_ON();
    delay1ms(VALVE_MOVE_TIME_MS);
    Valve_ReleaseIO();      /* 释放引脚，降低功耗 */
}

/*==================== 开阀 ====================*/
void Valve_Open(void)
{
    Valve_Init();
    delay1ms(VALVE_DEADBAND_MS);
    VALVE_DIR2_ON();
    delay1ms(VALVE_MOVE_TIME_MS);
    Valve_ReleaseIO();
}