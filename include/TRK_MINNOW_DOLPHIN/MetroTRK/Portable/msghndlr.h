#ifndef METROTRK_PORTABLE_MSGHNDLR_H
#define METROTRK_PORTABLE_MSGHNDLR_H

#include "PowerPC_EABI_Support/MetroTRK/trk.h"

DSError TRKDoConnect(TRKBuffer* message);
DSError TRKDoDisconnect(TRKBuffer* message);
DSError TRKDoReset(TRKBuffer* message);
DSError TRKDoOverride(TRKBuffer* message);
DSError TRKDoVersions(TRKBuffer* message);
DSError TRKDoSupportMask(TRKBuffer* message);
DSError TRKDoReadMemory(TRKBuffer* message);
DSError TRKDoWriteMemory(TRKBuffer* message);
DSError TRKDoReadRegisters(TRKBuffer* message);
DSError TRKDoWriteRegisters(TRKBuffer* message);
DSError TRKDoContinue(TRKBuffer* message);
DSError TRKDoStep(TRKBuffer* message);
DSError TRKDoStop(TRKBuffer* message);
DSError TRKDoSetOption(TRKBuffer* message);

#endif
