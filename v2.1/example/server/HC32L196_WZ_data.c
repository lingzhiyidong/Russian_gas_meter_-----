#include "HC32L196_WZ_data.h"


const char BUILD_TIME[] = __TIME__;  // "09:52:59"
const char BUILD_DATE[] = __DATE__;  // "Jun 25 2026"

//流量数据 
FrameStruct_t fst={0};

// 基表型号名称查表 (与上面枚举一一对应)
const char *const meterModelTable[] = {
    "G4",  // 0x00
    "G1.6",       // 0x01
    "G2.5",       // 0x02
    "G4",         // 0x03
    "G6",         // 0x04
    "G10",        // 0x05
    "G16",        // 0x06
    "G25",        // 0x07
    "G40"         // 0x08
};