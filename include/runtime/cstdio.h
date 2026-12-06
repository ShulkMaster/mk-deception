#ifndef MKD_RUNTIME_CSTDIO_H
#define MKD_RUNTIME_CSTDIO_H

#include "dolphin/types.h"
#include "runtime/cstdarg.h"

#ifdef __cplusplus
extern "C" {
#endif

enum __ReadProcActions {
    __GetAChar,
    __UngetAChar,
    __TestForError,
};

typedef struct __InStrCtrl {
    char* NextChar;
    int NullCharDetected;
} __InStrCtrl;

int __StringRead(void* context, int character, int action);

int sprintf(char* output, const char* format, ...);
int vsprintf(char* output, const char* format, __va_list args);
int snprintf(char* output, size_t size, const char* format, ...);

int printf(const char* format, ...);

void* __FileWrite(void* pFile, const char* pBuffer, size_t char_num);
void* __StringWrite(void* pCtrl, const char* pBuffer, size_t char_num);

#ifdef __cplusplus
}
#endif

#endif
