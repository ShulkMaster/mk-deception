#ifndef MW_MWFILE_H
#define MW_MWFILE_H

#ifdef __cplusplus
class mwFile;
class mwFileCommand;
#else
typedef struct mwFile mwFile;
typedef struct mwFileCommand mwFileCommand;
#endif

#include "dolphin/types.h"
#include "mw/mwTargetMemAlign.h"

typedef struct _mwFileInitParam {
    u32 file_handle_tracking_size;
    unsigned short max_open_files;
    unsigned short field_0x06;
    unsigned short max_commands;
    unsigned short field_0x0A;
    u32 flags;
    unsigned short command_retries;
    unsigned short field_0x12;
    void* allocator_context;
    u32 field_0x18;
} mwFileInitParam;

typedef enum mwFileSeekOrigin {
    MWF_SEEK_START,
    MWF_SEEK_CURRENT,
    MWF_SEEK_END
} mwFileSeekOrigin;

typedef enum mwFileError {
    MWFILE_ERROR_NONE = 0,
    MWFILE_ERROR_ABORTED = -16,
    MWFILE_ERROR_COVER_OPEN = -19,
    MWFILE_ERROR_NO_DISK = -20,
    MWFILE_ERROR_WRONG_DISK = -21,
    MWFILE_ERROR_DRIVE = -22,
    MWFILE_ERROR_FATAL = -23
} mwFileError;

typedef enum mwFileErrorState {
    MWFILE_ERROR_STATE_RAISED = 0,
    MWFILE_ERROR_STATE_CLEARED = 1
} mwFileErrorState;

typedef void (*mwFileErrorCallback)(mwFileErrorState state, mwFileError error,
                                    const char* path, mwFileCommand* command,
                                    void* context);

typedef union mwFileAsyncValue {
    void* pointer;
    mwFile* file;
    u32 bytes;
} mwFileAsyncValue;

typedef struct _mwFileAsyncResult {
    mwFileAsyncValue value;
    int error;
} mwFileAsyncResult;

typedef void (*mwFileCallback)(mwFileCommand* command, mwFileAsyncResult result,
                               void* arg);

#ifdef __cplusplus
extern "C" {
#endif

void mwFileGetDefaultInitParam(mwFileInitParam* param);
int mwFileInit(mwFileInitParam* param);
int mwFileMountPath(const char* mount, const char* path);
int mwFileUnmount(const char* mount);
int mwFileSetErrorCallback(const char* mount, mwFileErrorCallback callback,
                           void* arg);
void mwFileTick(void);
int mwFileClose(mwFile* file);
mwFile* mwFileOpen(const char* path, int flags);
mwFileCommand* mwFileOpenAsync(const char* path, int flags,
                               mwFileCallback callback, void* arg);
mwFileCommand* mwFileCloseAsync(mwFile* file, mwFileCallback callback,
                                void* arg);
mwFileCommand* mwFileReadAsync(mwFile* file, unsigned long long offset, void* buffer,
                               u32 length, unsigned char priority,
                               mwFileCallback callback, void* arg);
mwFileCommand* mwFileWriteAsync(mwFile* file, long long offset, void* buffer,
                                u32 length, unsigned char priority,
                                mwFileCallback callback, void* arg);
unsigned char mwFileIsCommandCompleted(mwFileCommand* command,
                                       mwFileAsyncResult* result);
mwFileAsyncResult mwFileWaitForCompletion(mwFileCommand* command);
int mwFileAbortCommand(mwFileCommand* command);
void mwFileFreeCommand(mwFileCommand* command);
long long mwFileTell(mwFile* file);
long long mwFileSeek(mwFile* file, long long offset, int origin);
long long mwFileGetSize(mwFile* file);
int mwFileOpenModeToFlags(const char* mode);

#ifdef __cplusplus
}
#endif

#endif
