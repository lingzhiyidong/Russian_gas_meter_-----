/* 编译期常量探针 v2：LOG_HOUT_LEN 原 header 已丢失，先按反解值 16 补上，
 * 再把两套地址表的全部宏展开成数值，用于与库内常量池逐项对号。*/
#define LOG_HOUT_LEN 16
#include "stdbool.h"
#include "ddl.h"
#include "eep_server.h"
#include "params_data.h"

const unsigned int PROBE_ADDR[] = {
    IDX_HOUR_ADDR,          /* 455 */
    IDX_DAY_ADDR,
    IDX_MONTH_ADDR,
    IDX_EVENT_ADDR,
    ADDR_HIST_HOUR,
    ADDR_HIST_HOUR_END,
    ADDR_HIST_DAY,
    ADDR_HIST_DAY_END,      /* 期望 0xF581 */
    ADDR_MONTH_DAY,         /* 期望 0xDD99 */
    ADDR_MONTH_DAY_END,     /* 期望 0xF581 */
    ADDR_EVENT_MONTH,
    ADDR_EVENT_MONTH_END,
    MOD_PARAM_END,
    MOD_UPLOAD_FREE,
    MOD_VALVE_CTRL,
    MOD_YEAR_MONTE_HIST,
    MOD_LOW_FLOW_CFG,
    MOD_HIGH_FLOW_CFG,
    MOD_NOGAS_CFG,
    MOD_UPLOAD_CFG,
    MOD_FREEZE_CFG,
    MOD_KEYCFG_CFG,
    MOD_VALVE_LEAK_CFG,
    MOD_COVER_DETECT,
};
