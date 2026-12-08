#ifndef MSL_CRITICAL_SECTION_H
#define MSL_CRITICAL_SECTION_H

#include "platform/os_types.h"

typedef struct MslCriticalSection {
    int reentry_count;
    void* owner_thread;
    OSMutex mutex;
    struct MslCriticalSection* next;
    int creation_line;
    int lock_lines[10];
    const char* creation_file;
    const char* lock_files[10];
    void* waiting_threads[10];
    struct MslCriticalSection* dependencies[10];
} MslCriticalSection;

RETAIL_LAYOUT_CHECK(MslCriticalSectionSize, sizeof(MslCriticalSection) == 0xCC);

#ifdef __cplusplus
extern "C" {
#endif
int InitCriticalCodeSection_DEBUG(
    MslCriticalSection* section, const char* file, int line);
int EnterCriticalCodeSection_DEBUG(
    MslCriticalSection* section, const char* file, int line);
int LeaveCriticalCodeSection_DEBUG(
    MslCriticalSection* section, const char* file, int line);
void UnInitCriticalSection(MslCriticalSection* section);
#ifdef __cplusplus
}
#endif

#endif
