#ifndef MKD_SOFDEC_SFD_LIBRARY_H
#define MKD_SOFDEC_SFD_LIBRARY_H

#include "dolphin/types.h"
#include "sofdec/sfd_transport.h"

typedef struct SfdLibraryConfig {
    SfdTransportRegistry* transport_registry;
    int timer_source;
} SfdLibraryConfig;

typedef struct SfdLibraryWork {
    int default_conditions[100];
    const SfdTransportRegistry* transport_registry_source;
    int timer_source;
    int field_0198;
    SfdErrorInfo error_info;
    SfdTimerLibraryWork timer_work;
    int buffer_work;
    SfdTransportRegistry transport_registry;
    int reset_in_progress;
    void* retained_adxt;
    SfdHandle* handles[8];
} SfdLibraryWork;

RETAIL_LAYOUT_CHECK(SfdLibraryWorkSizeCheck, sizeof(SfdLibraryWork) == 0x224);
RETAIL_LAYOUT_CHECK(SfdLibraryConfigSizeCheck,
    sizeof(SfdLibraryConfig) == 0x08);

extern SfdLibraryWork SFLIB_libwork;
extern int sflib_sizeof_sfdhn;
extern void* SFD_pts_error_msg;
extern SfdHandle* sfd_hn_last;
extern const char SFLIB_version_str[0x54];

int SFD_Init(SfdLibraryConfig* config);
int SFD_Finish(void);
int SFD_IsVersionCompatible(const char* version, int handle_size);

#endif
