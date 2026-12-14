#ifndef MK_STRUCT_H
#define MK_STRUCT_H

#include "runtime/mk_vtbl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MkHdr MkHdr;
typedef void (*MkHdrDestroyFn)(MkHdr* hdr);
typedef MkHdr* (*MkHdrCastFn)(MkHdr* hdr);

typedef struct MkHdrVtable {
    MkHdrCastFn fn0;
    MkHdrCastFn fn1;
    MkHdrCastFn fn2;
    MkVtblFn fn3;
    MkHdrDestroyFn destroy;
} MkHdrVtable;

struct MkHdr {
    union {
        MkVtable5* vtbl;
        MkHdrVtable* typed_vtbl;
        MkVtableMkxRpLight* light_vtbl;
    };
    unsigned int instance;
};

#define MK_LIVE(p, inst) ((p) ? ((p)->instance == (inst) ? (p) : 0) : 0)
#define MK_HDR_LIVE(p, inst) \
    ((p) ? (((MkHdr*)(p))->instance == (inst) ? (p) : 0) : 0)

typedef struct MkHdrLatch {
    MkHdr* hdr;
    unsigned int instance;
} MkHdrLatch;

typedef struct MkProcLatch {
    struct MkProc* proc;
    unsigned int instance;
} MkProcLatch;

typedef struct MkObjRef {
    struct MkObj* obj;
    unsigned int instance;
} MkObjRef;

typedef struct ScreenObjLatch {
    struct ScreenObj* object;
    unsigned int instance;
} ScreenObjLatch;

typedef struct StringObjLatch {
    struct StringObj* object;
    unsigned int instance;
} StringObjLatch;

typedef struct MkObjLatch {
    MkHdr hdr;
    MkHdr* obj;
    unsigned int obj_instance;
} MkObjLatch;

typedef struct MkPtr {
    MkHdr* hdr;
    struct MkPtr* next;
    struct MkPtr* prev;
    struct MkPtr** list;
    unsigned int instance;
    union {
        unsigned int flags_word;
        struct {
            unsigned char no_own : 1;
            unsigned char flags_pad : 7;
            unsigned char flags_rest[3];
        } f;
    };
} MkPtr;

#define MKPTR_NO_OWN(p) ((p)->f.no_own != 0)

typedef void (*MkListApplyFn)(MkHdr* hdr);

extern MkPtr* free_mkptrs;
extern MkPtr* mkptr_list;
extern MkPtr* master_clean_up_list;
extern int global_instance_ctr;

MkHdr* get_mkhdr_generic(unsigned int size);
void vdestroy_mkhdr_generic(MkHdr* hdr);
MkHdr* get_mkhdr(void* vtbl, unsigned int size);
void apply_to_mklist(MkListApplyFn fn, MkPtr** list);
MkPtr* find_in_mklist(MkHdr* hdr, MkPtr** list);
void insert_mkptr_before(MkPtr* insert, MkPtr* before);
void append_mkptr_after(MkPtr* insert, MkPtr* after);
void insert_mkptr(MkPtr* insert, MkPtr** list);
void discard_list(MkPtr** list);
void discard_mkptrs(MkPtr* head);
void destroy_mkptrs(MkPtr* head);
void destroy_mkptr(MkPtr* ptr);

static inline void discard_stale_mkptr(MkPtr* ptr) {
    ptr->hdr = 0;
    destroy_mkptr(ptr);
}

static inline MkPtr* discard_stale_mkptr_and_advance(MkPtr* ptr) {
    MkPtr* next = ptr->next;

    discard_stale_mkptr(ptr);
    return next;
}
void mk_pull_destroy(MkHdr* hdr, MkPtr** list);
void mk_pull_discard(MkHdr* hdr, MkPtr** list);
MkPtr* mk_pull(MkHdr* hdr, MkPtr** list);
MkPtr* mk_append_after_mkptr(MkHdr* hdr, MkPtr* after);
MkPtr* mk_append(MkHdr* hdr, MkPtr** list);
MkPtr* mk_insert_no_own(MkHdr* hdr, MkPtr** list);
MkPtr* mk_insert(MkHdr* hdr, MkPtr** list);
MkPtr* get_mkptr_not_owns_mkhdr(MkHdr* hdr);
MkPtr* get_mkptr_owns_mkhdr(MkHdr* hdr);
int get_mkptr_count(void);

static inline int mklist_is_valid(MkPtr** list) {
    return list != 0;
}
void init_free_mkptrs(void);
void mk_system_reset(void);
void mk_system_init(void);
void purge_master_clean_up_list(void);
MkPtr* next_mkptr(MkPtr* ptr);
MkPtr* first_mkptr(MkPtr** list);
MkHdr* first_mkhdr(MkPtr** list);
void mk_set_instance(unsigned int* instance_out);
void destroy_list(MkPtr** list);
MkHdr* as_mkhdr(MkHdr* hdr);
void mkhdr_memfree(MkHdr* hdr);

#ifdef __cplusplus
}
#endif

#endif
