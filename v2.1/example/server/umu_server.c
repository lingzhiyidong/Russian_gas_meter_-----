#include "umu_server.h"
#include "params_data.h"



/*滤波=============================================================================================*/
#define WINDOW_SIZE 7 //平均滤波个数
typedef struct {
	uint32_t flow_wc[WINDOW_SIZE];	//工况瞬时流量 单位0.01/L
	uint32_t flowSum;
	uint8_t index;
	uint8_t count;
}Flow_Case;

static Flow_Case flow_case ={
.count =0,.flowSum=0,.flow_wc={0},.index=0
};


/*============================================================================================*/
