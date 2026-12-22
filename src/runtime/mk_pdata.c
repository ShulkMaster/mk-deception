#include "runtime/mk_pdata.h"

#include "runtime/cstring.h"
#include "runtime/mk_proc.h"
#include "runtime/mk_struct.h"

MkHdr* get_mkpdata_generic(int size) {
    return get_mkhdr(&vtbl_mkpdata_generic, size);
}

void destroy_mkpdata_generic(MkHdr* pdata) {
    pdata->instance = 0;
    mkhdr_memfree(pdata);
}

void vdestroy_mkpdata_generic(MkHdr* pdata) {
    destroy_mkpdata_generic(pdata);
}

MkProc* _create_mkproc_generic_nostack(int proc_id, int priority, MkProcEntryFn proc_fn,
                                       int pdata_size, void* pdata_out) {
    MkProc* mkproc;
    MkProcFlags flags;

    flags.value = 0;
    if (pdata_out != 0) {
        flags.bits.requires_pdata = 1;
    }
    mkproc = get_mkproc_nostack(flags);
    if (pdata_out != 0) {
        *(MkHdr**)pdata_out = get_mkpdata_generic(pdata_size);
        return create_mkproc(priority, mkproc, proc_id, proc_fn, *(MkHdr**)pdata_out);
    } else {
        return create_mkproc(priority, mkproc, proc_id, proc_fn, 0);
    }
}

MkProc* _create_mkproc_generic_tinystack(int proc_id, int priority, MkProcEntryFn proc_fn,
                                         int pdata_size, void* pdata_out) {
    MkProc* mkproc;
    MkProcFlags flags;

    flags.value = 0;
    if (pdata_out != 0) {
        flags.bits.requires_pdata = 1;
    }
    mkproc = get_mkproc_tinystack(flags);
    if (pdata_out != 0) {
        *(MkHdr**)pdata_out = get_mkpdata_generic(pdata_size);
        return create_mkproc(priority, mkproc, proc_id, proc_fn, *(MkHdr**)pdata_out);
    } else {
        return create_mkproc(priority, mkproc, proc_id, proc_fn, 0);
    }
}

MkProc* _create_mkproc_generic_bigstack(int proc_id, int priority, MkProcEntryFn proc_fn,
                                        int pdata_size, void* pdata_out) {
    MkProc* mkproc;
    MkProcFlags flags;

    flags.value = 0;
    if (pdata_out != 0) {
        flags.bits.requires_pdata = 1;
    }
    mkproc = get_mkproc_bigstack(flags);
    if (pdata_out != 0) {
        *(MkHdr**)pdata_out = get_mkpdata_generic(pdata_size);
        return create_mkproc(priority, mkproc, proc_id, proc_fn, *(MkHdr**)pdata_out);
    } else {
        return create_mkproc(priority, mkproc, proc_id, proc_fn, 0);
    }
}

MkProc* create_mkproc_fx(int proc_id, MkProcEntryFn proc_fn, MkHdr** pdata_out) {
    MkProc* mkproc;

    mkproc = _create_mkproc_generic_nostack(proc_id, 0x20, proc_fn, 0xC, pdata_out);
    return mkproc;
}

void zero_pdata_payload(int size, MkHdr* dest) {
    MkHdrVtable* saved_vtbl;
    unsigned int saved_instance;

    saved_vtbl = dest->vtbl;
    saved_instance = dest->instance;
    memset(dest, 0, size);
    dest->vtbl = saved_vtbl;
    dest->instance = saved_instance;
}
