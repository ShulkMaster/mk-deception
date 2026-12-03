#include "amcstubs/AmcExi2Stubs.h"
#include "dolphin/base/PPCArch.h"
#include "dolphin/os/OSCache.h"
#include "dolphin/exi.h"
#include "dolphin/os.h"
#include "PowerPC_EABI_Support/MetroTRK/trk.h"
#include "TRK_MINNOW_DOLPHIN/Os/dolphin/dolphin_trk_glue.h"
#include "dolphin/UDP_Stubs.h"
#include "dolphin/EXI2_DDH_GCN.h"
#include "runtime/asm_sequences.inc"

typedef int (*DBInitializeFn)(volatile u8** input_pending,
                              EXICallback callback);
typedef int (*DBControlFn)(void);
typedef int (*DBReadFn)(u8* destination, int size);
typedef int (*DBWriteFn)(const u8* source, int size);

struct DBCommTable {
    DBInitializeFn initialize;
    DBControlFn initialize_interrupts;
    DBControlFn shutdown;
    DBControlFn peek;
    DBReadFn read;
    DBWriteFn write;
    DBControlFn open;
    DBControlFn close;
    DBControlFn pre_continue;
    DBControlFn post_stop;
};

int Hu_IsStub(void);
int gdev_cc_initialize(volatile u8** input_pending, EXICallback callback);
int gdev_cc_shutdown(void);
int gdev_cc_open(void);
int gdev_cc_close(void);
int gdev_cc_read(u8* destination, int size);
int gdev_cc_write(const u8* source, int size);
int gdev_cc_peek(void);
int gdev_cc_pre_continue(void);
int gdev_cc_post_stop(void);
int gdev_cc_initinterrupts(void);

void TRKInterruptHandler(void);

asm void TRKLoadContext(OSContext* context, u32 exception_id)
{
    SEQ_TRKLoadContext();
}

BOOL _MetroTRK_Has_Framing;
u8 TRK_Use_BBA;

struct DBCommTable gDBCommTable = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

void TRKEXICallBack(s32 interrupt, OSContext* context)
{
    OSEnableScheduler();
    TRKLoadContext(context, 0x500);
}

int InitMetroTRKCommTable(int hardware_id)
{
    int result = 1;

    OSReport("Devkit set to : %ld\n", hardware_id);
    TRK_Use_BBA = 0;

    if (hardware_id == 2) {
        OSReport("MetroTRK : Set to BBA\n");
        TRK_Use_BBA = 1;
        gDBCommTable.initialize = udp_cc_initialize;
        gDBCommTable.open = udp_cc_open;
        gDBCommTable.close = udp_cc_close;
        gDBCommTable.read = udp_cc_read;
        gDBCommTable.write = udp_cc_write;
        gDBCommTable.shutdown = udp_cc_shutdown;
        gDBCommTable.peek = udp_cc_peek;
        gDBCommTable.pre_continue = udp_cc_pre_continue;
        gDBCommTable.post_stop = udp_cc_post_stop;
        gDBCommTable.initialize_interrupts = 0;
        return 0;
    } else if (hardware_id == 1) {
        OSReport("MetroTRK : Set to GDEV hardware\n");
        result = Hu_IsStub();
        gDBCommTable.initialize = gdev_cc_initialize;
        gDBCommTable.open = gdev_cc_open;
        gDBCommTable.close = gdev_cc_close;
        gDBCommTable.read = gdev_cc_read;
        gDBCommTable.write = gdev_cc_write;
        gDBCommTable.shutdown = gdev_cc_shutdown;
        gDBCommTable.peek = gdev_cc_peek;
        gDBCommTable.pre_continue = gdev_cc_pre_continue;
        gDBCommTable.post_stop = gdev_cc_post_stop;
        gDBCommTable.initialize_interrupts = gdev_cc_initinterrupts;
    } else if (hardware_id == 0) {
        OSReport("MetroTRK : Set to AMC DDH hardware\n");
        result = AMC_IsStub();
        gDBCommTable.initialize = ddh_cc_initialize;
        gDBCommTable.open = ddh_cc_open;
        gDBCommTable.close = ddh_cc_close;
        gDBCommTable.read = ddh_cc_read;
        gDBCommTable.write = ddh_cc_write;
        gDBCommTable.shutdown = ddh_cc_shutdown;
        gDBCommTable.peek = ddh_cc_peek;
        gDBCommTable.pre_continue = ddh_cc_pre_continue;
        gDBCommTable.post_stop = ddh_cc_post_stop;
        gDBCommTable.initialize_interrupts = ddh_cc_initinterrupts;
    } else {
        OSReport("MetroTRK : Set to UNKNOWN hardware. (%ld)\n", hardware_id);
        OSReport("MetroTRK : Invalid hardware ID passed from OS\n");
        OSReport("MetroTRK : Defaulting to GDEV Hardware\n");
    }
    return result;
}

DSError TRKInitializeIntDrivenUART(u32 address, u32 channel, u32 unused,
                                   volatile u8** input_pending)
{
    gDBCommTable.initialize(input_pending, TRKEXICallBack);
    gDBCommTable.open();
    return 0;
}

void EnableEXI2Interrupts(void)
{
    if (!TRK_Use_BBA && gDBCommTable.initialize_interrupts != 0) {
        gDBCommTable.initialize_interrupts();
    }
}

int TRKPollUART(void)
{
    return gDBCommTable.peek();
}

int TRKReadUARTN(u8* destination, int size)
{
    return gDBCommTable.read(destination, size) == 0 ? 0 : -1;
}

DSError TRKWriteUARTN(const void* source, u32 size)
{
    return gDBCommTable.write((const u8*)source, size) == 0 ? 0 : -1;
}

void ReserveEXI2Port(void)
{
    gDBCommTable.post_stop();
}

void UnreserveEXI2Port(void)
{
    gDBCommTable.pre_continue();
}

void TRK_board_display(const char* message)
{
    OSReport("%s\n", message);
}

void InitializeProgramEndTrap(void)
{
    static const u32 EndofProgramInstruction = 0x00454E44;
    u8* halt = (u8*)PPCHalt;

    TRK_memcpy(halt + 4, &EndofProgramInstruction, sizeof(EndofProgramInstruction));
    ICInvalidateRange(halt + 4, sizeof(EndofProgramInstruction));
    DCFlushRange(halt + 4, sizeof(EndofProgramInstruction));
}

void TRKUARTInterruptHandler(void)
{
}
