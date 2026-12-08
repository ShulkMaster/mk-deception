#include "cri/mps.h"
#include "sofdec/uty_mem.h"
#include "cri/cri_build.h"

/* TODO: [review] link-exact .bss order relies on RE4-backed shape: unreferenced
 * mpslib_init_cnt, plain-static mpslib_check_handle, and stripped MPS_GetVerStr. */
static MpsHandle* mpslib_hn_last;
static const char* cri_verstr_ptr;
MpsLibWork* MPSLIB_libwork;
static s32 mpslib_init_cnt;

const char MPSLIB_version_str[] =
    "\nCRI MPS/GC Ver.1.924 Build:" MPS_BUILD_DATE " " MPS_BUILD_TIME "\n\0"
    CRI_BUILD_APPEND;

static int mpslib_check_handle(MpsHandle* handle) {
    mpslib_hn_last = handle;
    if (handle == 0 || handle->state == 1) {
        return -1;
    }
    return 0;
}

const char* MPS_GetVerStr(void) {
    cri_verstr_ptr = MPSLIB_version_str;
    return MPSLIB_version_str;
}

int MPS_Destroy(MpsHandle* handle) {
    int invalid;

    mpslib_hn_last = handle;
    if (handle == 0) {
        invalid = -1;
    } else if (handle->state == 1) {
        invalid = -1;
    } else {
        invalid = 0;
    }
    if (invalid != 0) {
        MpsLibWork* work = MPSLIB_libwork;
        int error = 0xFF020103;

        work->error_info.error = error;
        if (work->error_info.callback != 0) {
            work->error_info.callback(work->error_info.object, error);
        }
        return error;
    }
    handle->state = 1;
    return 0;
}

static void mpslib_InitPket(MpsPacketHeader* header) {
    header->pts = -1;
    header->dts = -1;
    header->stream_id = -1;
    header->stream_type = -1;
    header->stream_index = -1;
    header->packet_length = -1;
    header->std_buffer_size = -1;
    header->payload_length = -1;
}

static void mpslib_InitSys(MpsSystemHeader* header) {
    header->header_length = -1;
    header->rate_bound = -1;
    header->audio_bound = -1;
    header->video_bound = -1;
    header->fixed_flag = -1;
    header->csps_flag = -1;
    header->audio_lock_flag = -1;
    header->video_lock_flag = -1;
}

static void mpslib_InitPack(MpsPackHeader* header) {
    header->scr = -1;
    header->is_mpeg1 = -1;
    header->mux_rate = -1;
}

static void mpslib_InitHn(MpsHandle* handle) {
    int i;

    UTY_MemsetDword((unsigned int*)handle, 0,
                    sizeof(*handle) / sizeof(unsigned int));
    handle->state = 2;
    handle->error_info.callback = 0;
    handle->error_info.object = 0;
    handle->error_info.error = 0;
    handle->packet_length_bytes = 2;
    mpslib_InitPack(&handle->headers.pack_header);
    mpslib_InitSys(&handle->headers.last_system_header);
    for (i = 0; i < 3; i++) {
        mpslib_InitSys(&handle->headers.system_headers[i]);
    }
    mpslib_InitPket(&handle->headers.packet_header);
    handle->field_D0 = 0;
    handle->decode_header = MPSDEC_DecHdMpeg1;
    handle->field_D8 = 0;
    handle->field_DC = 0;
    handle->field_E0 = 0;
    handle->system_callback = 0;
    handle->system_object = 0;
}

static MpsHandle* mpslib_SearchFreeHn(void) {
    MpsLibWork* work = MPSLIB_libwork;
    MpsHandle* handle = work->handles;
    int i;

    for (i = 0; i < work->handle_count; i++) {
        if (handle->state == 1) {
            return handle;
        }
        handle++;
    }
    return 0;
}

MpsHandle* MPS_Create(void) {
    MpsHandle* handle;

    handle = mpslib_SearchFreeHn();
    if (handle == 0) {
        return 0;
    }
    mpslib_InitHn(handle);
    return handle;
}

int MPSLIB_CheckHn(MpsHandle* handle) {
    mpslib_hn_last = handle;
    if (handle == 0) {
        return -1;
    }
    return -(handle->state == 1);
}

static void mpslib_SetErrFnSub(MpsErrorInfo* info, MpsErrorCallback callback,
                               MpsCallbackObject object) {
    info->callback = callback;
    info->object = object;
}

int MPS_SetErrFn(MpsHandle* handle, MpsErrorCallback callback,
                 MpsCallbackObject object) {
    int invalid;

    if (handle == 0) {
        mpslib_SetErrFnSub(&MPSLIB_libwork->error_info, callback, object);
    } else {
        mpslib_hn_last = handle;
        if (handle == 0) {
            invalid = -1;
        } else if (handle->state == 1) {
            invalid = -1;
        } else {
            invalid = 0;
        }
        if (invalid != 0) {
            MpsLibWork* work = MPSLIB_libwork;
            int error = 0xFF020101;

            work->error_info.error = error;
            if (work->error_info.callback != 0) {
                work->error_info.callback(work->error_info.object, error);
            }
            return error;
        }
        mpslib_SetErrFnSub(&handle->error_info, callback, object);
    }
    return 0;
}

static void mpslib_SetErrSub(MpsErrorInfo* info, int error) {
    info->error = error;
    if (error != 0 && info->callback != 0) {
        info->callback(info->object, error);
    }
}

int MPSLIB_SetErr(MpsHandle* handle, int error) {
    if (handle == 0) {
        mpslib_SetErrSub(&MPSLIB_libwork->error_info, error);
    } else {
        mpslib_SetErrSub(&handle->error_info, error);
    }
    return error;
}

void MPSLIB_InitErrInf(MpsErrorInfo* info) {
    info->callback = 0;
    info->object = 0;
    info->error = 0;
}

void MPS_Finish(void) {
    MpsLibWork* work;
    MpsHandle* handle;
    int i;
    int handle_count;

    work = MPSLIB_libwork;
    handle_count = work->handle_count;
    handle = work->handles;
    for (i = 0; i < handle_count; i++) {
        if (handle->state != 1) {
            MPS_Destroy(handle);
        }
        handle++;
    }
    MPSDEC_Finish();
    MPSGET_Finish();
}

static inline s32 mpslib_clear_handles(MpsHandle* handles, s32 count) {
    s32 i;

    for (i = 0; i < count; i++) {
        handles[i].state = 1;
    }
    return 0;
}

static s32 mpslib_InitLibWork(int handle_count, MpsLibWork* work) {
    MPSLIB_libwork = work;
    UTY_MemsetDword((unsigned int*)work, 0,
                    (sizeof(MpsLibWork) +
                     (handle_count - 1) * sizeof(MpsHandle)) /
                        sizeof(unsigned int));
    MPSLIB_InitErrInf(&MPSLIB_libwork->error_info);
    MPSLIB_libwork->handle_count = handle_count;
    return mpslib_clear_handles(MPSLIB_libwork->handles, handle_count);
}

int MPS_Init(int handle_count, MpsLibWork* work) {
    static const unsigned int test_wrok = 0x01020304;
    s32 result;

    cri_verstr_ptr = MPSLIB_version_str;
    if (*(const unsigned char*)&test_wrok != 1) {
        for (;;) {
            ((void (*)(void))-1)();
        }
    }

    result = mpslib_InitLibWork(handle_count, work);
    if (result != 0) {
        return result;
    }
    MPSDEC_Init();
    MPSGET_Init();
    return 0;
}
