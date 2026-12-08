#ifndef MKD_CRI_ADXF_INTERNAL_H
#define MKD_CRI_ADXF_INTERNAL_H

#include "cri/sj.h"
#include "dolphin/types.h"

typedef struct ADXStream ADXStream;

typedef struct ADXFCommandRecord {
    u8 command;
    u8 phase;
    u16 sequence;
    struct ADXFFile* file;
    s32 position;
    s32 length;
} ADXFCommandRecord;

typedef struct ADXFFile {
    s8 used;
    s8 state;
    s8 sjflag;
    s8 stop_requested;
    ADXStream* stm;
    SJ* sj;
    s32 ptid;
    s32 flid;
    s32 skpos;
    s32 fnsct;
    s32 rqsct;
    s32 rdsct;
    void* buf;
    s32 bsize;
    u8 reserved_2C[0x18];
} ADXFFile;

RETAIL_LAYOUT_CHECK(ADXFCommandRecordSizeCheck,
    sizeof(ADXFCommandRecord) == 0x10);
RETAIL_LAYOUT_CHECK(ADXFFileSizeCheck, sizeof(ADXFFile) == 0x44);

extern int adxf_hstry_no;
extern u16 adxf_cmd_ncall[16];
extern ADXFCommandRecord adxf_cmd_hstry[16];
extern int adxf_ocbi_fg;
extern ADXFFile adxf_obj[16];

void ADXF_CloseAll(void);

void ADXF_Finish(void);
void ADXF_Init(void);
void ADXF_ExecServer(void);
void ADXF_Close(ADXFFile* file);
s32 ADXF_Stop(ADXFFile* file);
void ADXF_Ocbi(void* address, u32 size);

#endif
