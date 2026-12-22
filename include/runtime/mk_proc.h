#ifndef MK_PROC_H
#define MK_PROC_H

#include "runtime/mk_struct.h"

typedef struct MkVtableMkproc MkVtableMkproc;
typedef struct MkProc MkProc;

typedef unsigned int MkProcStackWord;

typedef float (*MkProcEntryFn)(void);
typedef void (*MkProcCallbackFn)(void);
typedef float (*MkProcJumpSleepFn)(MkProcEntryFn entry, float ticks);

typedef struct MkProcFlagBits {
    unsigned int requires_pdata : 1;
    unsigned int requires_pdata_once_created : 1;
    unsigned int no_destroy : 1;
    unsigned int use_game_speed : 1;
    unsigned int skip_if_paused : 1;
    unsigned int game_info : 1;
    unsigned int pad : 26;
} MkProcFlagBits;

typedef union MkProcFlags {
    int value;
    MkProcFlagBits bits;
} MkProcFlags;

static inline MkProcFlags mkproc_init_flags_none(void) {
    MkProcFlags flags;

    flags.value = 0;
    return flags;
}

static inline MkProcFlags mkproc_init_flags_for_pdata(MkHdr** pdata_out) {
    MkProcFlags flags;

    flags.value = 0;
    if (pdata_out != 0) {
        flags.bits.requires_pdata = 1;
    }
    return flags;
}

static inline MkProcFlags mkproc_init_flags_with_pdata(void) {
    MkProcFlags flags;

    flags.value = 0;
    flags.bits.requires_pdata = 1;
    return flags;
}

struct MkProc {
    union {
        MkHdr hdr;
        MkVtableMkproc* vtbl;
    };
    int pid;
    float sleep_ticks;
#ifdef VERSION_GQNE5D
    float saved_f14;
    float saved_f15;
    float saved_f16;
    float saved_f17;
    float saved_f18;
    float saved_f19;
    float saved_f20;
    float saved_f21;
    float saved_f22;
    float saved_f23;
    float saved_f24;
    float saved_f25;
    float saved_f26;
    float saved_f27;
    float saved_f28;
    float saved_f29;
    float saved_f30;
    float saved_f31;
    int saved_r14;
    int saved_r15;
    int saved_r16;
    int saved_r17;
    int saved_r18;
    int saved_r19;
    int saved_r20;
    int saved_r21;
    int saved_r22;
    int saved_r23;
    int saved_r24;
    int saved_r25;
    int saved_r26;
    int saved_r27;
    int saved_r28;
    int saved_r29;
    int saved_r30;
    int saved_r31;
    int saved_cr;
    int return_sp;
#endif
#if defined(VERSION_SLUS_208_81) && !defined(VERSION_4D570019)
    unsigned int saved_s8[4];
    unsigned int saved_s0[4];
    unsigned int saved_s1[4];
    unsigned int saved_s2[4];
    unsigned int saved_s3[4];
    unsigned int saved_s4[4];
    unsigned int saved_s5[4];
    unsigned int saved_s6[4];
    unsigned int saved_s7[4];
    float saved_f20;
    float saved_f21;
    float saved_f22;
    float saved_f23;
    float saved_f24;
    float saved_f25;
    float saved_f26;
    float saved_f27;
    float saved_f28;
    float saved_f29;
    float saved_f30;
    float saved_f31;
#endif
#ifdef VERSION_4D570019
    unsigned int saved_ebx;
    unsigned int saved_esi;
    unsigned int saved_edi;
    unsigned int saved_ebp;
#endif
    MkProcFlags flags;
    int priority;
    MkProcCallbackFn pre_destroy;
    MkProcCallbackFn destroy_cb;
    MkProcEntryFn entry;
    int saved_lr;
    MkPtr* pdata_list;
    MkPtr* pdata_list_b;
    unsigned char* stack_top;
    unsigned char* stack_ptr;
};

#define MKPROC_FROM_HDR(hdr_) ((MkProc*)(hdr_))

extern int _paused;
extern MkHdr* apdata;
extern MkProc* aproc_nodestroy;
extern MkProc* aproc;
extern float _mkproc_sleep_ticks;
extern MkPtr* active_proc_list;
extern int network_pause_procs;

void mkproc_die(void);
void dispatch_nostack(void);
void sleep_nostack(void);
void system_stack_nostack(void);
void local_stack_nostack(void);
float jump_sleep_nostack(MkProcEntryFn entry, float ticks);
void dispatch_tinystack(void);
void sleep_tinystack(void);
void system_stack_tinystack(void);
void local_stack_tinystack(void);
float jump_sleep_tinystack(MkProcEntryFn entry, float ticks);
void dispatch_bigstack(void);
void sleep_bigstack(void);
void system_stack_bigstack(void);
void local_stack_bigstack(void);
float jump_sleep_bigstack(MkProcEntryFn entry, float ticks);
void mkproc_dispatch(void);
#ifdef __cplusplus
extern "C"
#endif
MkHdr* pdata_of_proc(MkProc* proc);
MkHdr* next_apdata(void);
MkProc* get_mkproc_bigstack(MkProcFlags flags);
MkProc* get_mkproc_tinystack(MkProcFlags flags);
MkProc* get_mkproc_nostack(MkProcFlags flags);

static inline MkProc* mkproc_get_bigstack_for_animation(void) {
    MkProcFlags flags;

    flags.value = 0;
    flags.bits.requires_pdata_once_created = 1;
    return get_mkproc_bigstack(flags);
}

static inline MkProc* mkproc_get_nostack_for_animation(void) {
    MkProcFlags flags;

    flags.value = 0;
    flags.bits.requires_pdata_once_created = 1;
    return get_mkproc_nostack(flags);
}
void xfer_proc(MkProc* proc, MkProcEntryFn entry);
#ifdef __cplusplus
extern "C"
#endif
MkProc* find_mkproc_pid(int pid);
void destroy_mkprocs_pid_from_list(int pid, MkPtr** list);
#ifdef __cplusplus
extern "C"
#endif
void destroy_mkprocs_pid(int pid);
void destroy_all_mkprocs(void);
void vdestroy_mkproc_bigstack(MkProc* proc);
void vdestroy_mkproc_tinystack(MkProc* proc);
void vdestroy_mkproc_nostack(MkProc* proc);
void destroy_mkproc_nostack(MkProc* proc);
void init_mkproc(void);
MkProc* create_mkproc(int priority, MkProc* proc, int pid, MkProcEntryFn entry, MkHdr* pdata);
void mkproc_change_priority(MkProc* proc, int priority);
void insert_new_mkproc(MkProc* proc);
float p_idle(void);

#endif
