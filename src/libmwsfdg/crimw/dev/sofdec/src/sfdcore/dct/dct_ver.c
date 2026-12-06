#include "sofdec/dct_fsri.h"
#include "cri/cri_build.h"

const char DCT_version_str[] =
"\nCRI DCT/GC Ver.1.932 Build:" DCT_BUILD_DATE " " DCT_BUILD_TIME "\n\0"
CRI_BUILD_APPEND;

static const char* cri_verstr_ptr;

const char* DCT_GetVerStr(void) {
    cri_verstr_ptr = DCT_version_str;
    return cri_verstr_ptr;
}
