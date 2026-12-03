#include "mw/mwFileHandle.h"
#include "mw/mwFileMemTraits.h"
#include "mw/mwFileMount.h"
#include "mw/mwFileServer.h"
#include "runtime/cstring.h"

typedef void (*mwFileTickCallback)(int);

union mwFileServerManagerStorage {
    uptr alignment;
    unsigned char bytes[sizeof(mwFileServerManagerMultiThreaded)];
};

static inline u32 _mwFileInitHandleTracking(mwFileInitParam* parameters)
{
    return parameters->file_handle_tracking_size;
}
enum {
    MWF_OPEN_WRITE_MODE = 0x1A,
    MWF_OPEN_APPEND_MODE = 0x16
};

static const u32 MWF_OPEN_READ = 1;

static mwFileServerManagerStorage sServerMemory;
static mwFileServerNotQueued sGenericServer;

static mwFileServerManagerMultiThreaded* spServers;
static mwFileTickCallback spTickCallback;

mwFileMutexStorage mwFileMultithreadedMemTraits::sMutexStorage;
mwFileMutex* mwFileMultithreadedMemTraits::spMemMutex;

RETAIL_LAYOUT_CHECK(mwFileSizeCheck, sizeof(mwFile) == 0x28);
RETAIL_LAYOUT_CHECK(mwFileInitParamSizeCheck, sizeof(mwFileInitParam) == 0x1C);
RETAIL_LAYOUT_CHECK(mwFileServerSizeCheck,
    sizeof(mwFileServerNotQueued) == 0x68);
RETAIL_LAYOUT_CHECK(mwFileServerManagerSizeCheck,
    sizeof(mwFileServerManagerMultiThreaded) == 0x8C);
RETAIL_LAYOUT_CHECK(mwFileMutexSizeCheck, sizeof(mwFileMutex) == 0x18);
static inline void setDefaultInitParam(mwFileInitParam* parameters)
{
    if (parameters != 0) {
        parameters->file_handle_tracking_size = 0x2000;
        parameters->max_open_files = 0x10;
        parameters->field_0x06 = 0;
        parameters->max_commands =
            parameters->max_open_files * 2;
        parameters->flags = 3;
        parameters->allocator_context = 0;
        parameters->command_retries = 10;
        parameters->field_0x18 = 0;
    }
}

extern "C" void mwFileEnumerateProfileData(void)
{
    _mwFileNoOp("mwFile: WARNING - profile data only available on metrics builds of mwFile\n");
}

extern "C" long long mwFileGetSize(mwFile* file)
{
    return file->getSize();
}

extern "C" long long mwFileTell(mwFile* file)
{
    return file->getPosition();
}

extern "C" long long mwFileSeek(
    mwFile* file, long long offset, int origin)
{
    int result = file->seek(offset, (mwFileSeekOrigin)origin);
    file->setError(result);
    if (result != 0) {
        _mwFileNoOp("mwFile: ERROR - invalid range for seek\n");
    }
    return file->getPosition();
}

int mwFileClose(mwFile* file)
{
    mwFileCommand* command;
    mwFileAsyncResult result;

    command = mwFileCloseAsync(file, 0, 0);
    if (command == 0) {
        return -2;
    }

    result = mwFileWaitForCompletion(command);
    mwFileFreeCommand(command);
    return result.value.bytes;
}

extern "C" mwFile* mwFileOpen(const char* path, int flags)
{
    mwFileCommand* command = mwFileOpenAsync(path, flags, 0, 0);
    if (command == 0) {
        return 0;
    }

    mwFileAsyncResult result = mwFileWaitForCompletion(command);
    mwFileFreeCommand(command);
    return result.value.file;
}

void _mwFileServiceThread()
{
    spServers->serviceThread();
}

void _mwFileTickEx(bool perform_callbacks)
{
    _mwFilePlatformTick();
    spServers->service();
    if (!_mwFilePlatformIsInServiceThread() && spTickCallback != 0) {
        spTickCallback(perform_callbacks ? 1 : 0);
    }
}

extern "C" void mwFileTick()
{
    _mwFilePlatformTick();
    spServers->service();
    if (!_mwFilePlatformIsInServiceThread() && spTickCallback != 0) {
        spTickCallback(false);
    }
}

extern "C" int mwFileOpenModeToFlags(const char* mode)
{
    int flags = 0;

    if (strchr(mode, 'r') != 0) {
        flags |= MWF_OPEN_READ;
    }
    if (strchr(mode, 'w') != 0) {
        flags |= MWF_OPEN_WRITE_MODE;
    }
    if (strchr(mode, 'a') != 0) {
        flags |= MWF_OPEN_APPEND_MODE;
    }
    if (strchr(mode, '+') != 0) {
        _mwFileNoOp("mwFile: ERROR - mwFile does not support reading and writing at the same time\n");
    }
    return flags;
}

extern "C" int mwFileInit(mwFileInitParam* parameters)
{
    mwFileInitParam default_parameters;
    int result;

    if (parameters == 0) {
        setDefaultInitParam(&default_parameters);
        parameters = &default_parameters;
    }

    if (_mwFileInitHandleTracking(parameters) !=
        parameters->file_handle_tracking_size) {
        _mwFileNoOp("mwFile: ERROR -- couldn't initialize file handle tracking\n");
        return 0;
    }

    mwFileCommand::sRetries = parameters->command_retries;
    mwFileDevice::initializeCallbacks(parameters->max_commands);

    if (spServers == 0) {
        spServers = new (sServerMemory.bytes)
            mwFileServerManagerMultiThreaded;
    }

    result = sGenericServer.initialize(parameters->max_commands);
    if (result != 0) {
        return result;
    }

    spServers->initialize(parameters->max_commands);
    spServers->addServer(&sGenericServer);

    result = _mwFileMountInit();
    if (result != 0) {
        _mwFileNoOp("mwFile: ERROR - initializing mounting system: %d\n", result);
        return result;
    }

    result = _mwFilePlatformInit(parameters);
    if (result != 0) {
        _mwFileNoOp("mwFile: ERROR - initializing platform-specific mwFile: %d\n", result);
        return result;
    }
    return 0;
}

extern "C" void mwFileGetDefaultInitParam(mwFileInitParam* parameters)
{
    setDefaultInitParam(parameters);
}

mwFileServerNotQueued* mwFileGetGenericCommandServer()
{
    return &sGenericServer;
}

int mwFileUnregisterFileServer(mwFileServer& server)
{
    spServers->removeServer(&server);
    return 0;
}

int mwFileRegisterFileServer(mwFileServer& server)
{
    spServers->addServer(&server);
    return 0;
}

void mwFileMultithreadedMemTraits::deallocate(void* object)
{
    mwFileMutexLock lock(*getMutex());
    mwFileMemTraits::deallocate(object);
}

void* mwFileMultithreadedMemTraits::allocate(
    size_t size, mwTargetMemAlign alignment, const char* name)
{
    mwFileMutexLock lock(*getMutex());
    return mwFileMemTraits::allocate(size, alignment, name);
}

mwFileMutex* mwFileMultithreadedMemTraits::getMutex()
{
    if (spMemMutex == 0) {
        spMemMutex = new (sMutexStorage.bytes) mwFileMutex;
    }
    return spMemMutex;
}
