#include "wdt.h"
#include "sys_run.h"
#include "sysinit.h"


//Program Size: Code=944 RO-data=224 RW-data=4 ZI-data=4612  

//https://admin.zjlbs.com:3443/login
//’À∫≈£∫lbsTest
//√‹¬Î£∫Lbs@2025.#
//43.137.77.97 18061
//lbswaw
//≥ı º√‹¬Î£∫Lbs@2025.#

int32_t main(void)
{
		userSys_Init();
    while(1){	
			Wdt_Feed();//Œππ∑
			NormalMode();
		}
}



