#include "cri/adx_stm.h"
#include "cri/adx_crs.h"
#include "cri/adx_tlk.h"
#include "cri/cri_cvfs.h"
#include "cri/adxf_internal.h"

int adxt_fssvr_enter_cnt;

void ADXT_ExecFsSvr(void)
{
    ADXCRS_Lock();
    if (adxt_fssvr_enter_cnt != 0) {
        ADXCRS_Unlock();
        return;
    }
    adxt_fssvr_enter_cnt = 1;
    ADXCRS_Unlock();

    adxt_fssvr_enter_cnt = 3;
    cvFsExecServer();
    adxt_fssvr_enter_cnt = 4;
    ADXSTM_ExecServer();
    adxt_fssvr_enter_cnt = 5;
    ADXF_ExecServer();
    adxt_fssvr_enter_cnt = 6;
    ADXSTM_ExecServer();
    adxt_fssvr_enter_cnt = 7;
    cvFsExecServer();
    adxt_fssvr_enter_cnt = 0;
}
