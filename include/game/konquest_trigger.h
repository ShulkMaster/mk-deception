#ifndef GAME_KONQUEST_TRIGGER_H
#define GAME_KONQUEST_TRIGGER_H

#include "dolphin/types.h"
#include "game/konquest_pdata.h"
#include "game/konquest_time.h"
#include "math/gxVect.h"
#include "runtime/mk_proc.h"

struct KonquestNpc;
struct KonquestObject;

typedef struct KonquestPuiRuntime KonquestPuiRuntime;
typedef struct KonquestTriggerRequirement KonquestTriggerRequirement;

struct KonquestTriggerScriptArgument {
    char pad00[0x10];
    int field_10;
};

struct KonquestTriggerDefinition {
    int type;
    unsigned int flags;
    Vec position;
    float radius;
    unsigned int script_index;
    int state;
    int source_type;
    union {
        struct KonquestTriggerScriptArgument* field_24;
        KonquestPuiRuntime* pui;
        struct KonquestNpc* source_npc;
    };
};

RETAIL_LAYOUT_CHECK(KonquestTriggerDefinitionSizeCheck,
    sizeof(struct KonquestTriggerDefinition) == 0x28);

struct KonquestTriggerFlags {
    KonquestFlagUnit bit7 : 1;
    KonquestFlagUnit pressed : 1;
    KonquestFlagUnit bit5 : 1;
    KonquestFlagUnit bit4 : 1;
    KonquestFlagUnit bit3 : 1;
    KonquestFlagUnit bit2 : 1;
    KonquestFlagUnit bit1 : 1;
    KonquestFlagUnit bit0 : 1;
};

struct KonquestTriggerStruct {
    MkHdr hdr;
    union {
        struct KonquestTriggerDefinition* owned_data;
        KonquestTriggerRequirement* requirement;
    };
    char* table_name;
    struct KonquestObject* object;
    unsigned int id;
    int tile_index;
    MkProc* script_proc;
    unsigned int script_proc_instance;
    struct KonquestTriggerFlags flag_bits;
#ifdef VERSION_GQNE5D
    char pad25[3];
#endif
    KonquestTime action_time;
    int timed_action;
};

void execute_trigger(struct KonquestTriggerStruct* trigger);
struct KonquestTriggerStruct* find_trigger_by_id(unsigned int id);

#endif
