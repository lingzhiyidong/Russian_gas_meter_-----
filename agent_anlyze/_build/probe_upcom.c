/* 编译期探针：打印 UpCommObj 的 sizeof 与全部字段偏移，用于把机器码里的硬编码偏移对上号 */
#include <stddef.h>
#include "stdbool.h"
#include "ddl.h"
#include "comm_ht_server.h"

#define OFF(f) ((unsigned int)offsetof(UpCommObj, f))

const unsigned int PROBE_UPCOM[] = {
    (unsigned int)sizeof(UpCommObj),
    OFF(tx_buf), OFF(rx_buf), OFF(tx_len), OFF(rx_len), OFF(rx_dataLen), OFF(tx_dataLen),
    OFF(Head), OFF(cmdCode), OFF(mid), OFF(comVer), OFF(cmd),
    OFF(netCon), OFF(comState), OFF(commCon), OFF(net_err), OFF(netErr_type), OFF(hostMode),
    OFF(imei), OFF(imsi), OFF(iccid), OFF(rssi), OFF(snr), OFF(reeiDJ), OFF(csq),
    OFF(realTimeCount), OFF(freezeCount), OFF(upNetEn), OFF(txCnt), OFF(addr),
    OFF(nextData), OFF(netDataEn), OFF(claseEn),
};
