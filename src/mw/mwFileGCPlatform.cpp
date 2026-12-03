#include "dolphin/os.h"
#include "dolphin/dvd.h"
#include "dolphin/os/OSCache.h"
#include "ctype.h"
#include "runtime/cstring.h"
#include "mw/mwFileGCPlatform.h"

namespace {
class gcnHostCloseCommand;
class gcnHostFlushCommand;
class gcnHostWriteCommand;
class gcnHostOpenCommand;
class gcnHostMountPoint;

struct gcnHostFileTraits {
    typedef gcnHostCloseCommand CloseCommand;
    typedef gcnHostFlushCommand FlushCommand;
    typedef gcnHostWriteCommand WriteCommand;
    typedef mwFileNotSupportedCommand ReadCommand;
};

class gcnHostFileHandle : public mwFileHandlePlugin<gcnHostFileTraits> {
public:
    gcnHostFileHandle(gcnHostMountPoint& mount_point, const mwFileString& path,
                      u32 open_flags);
    virtual ~gcnHostFileHandle();
    int open(const char* path);
    int close();

    FILE* host_file;
};

class gcnHostOpenCommand : public mwFileCommandPlugin<gcnHostOpenCommand> {
public:
    gcnHostOpenCommand(mwFileCallback completion_callback, void* completion_data,
                       const mwFileString& path, u32 open_flags,
                       gcnHostMountPoint& mount_point);
    virtual ~gcnHostOpenCommand();
    virtual mwFileAsyncResult getResult() const;
    int handleNotStartedState();
    int serviceState(int state)
    {
        switch (state) {
        case 0:
            return handleNotStartedState();
        }
        return mwFileCommandPlugin<gcnHostOpenCommand>::serviceState(state);
    }

private:
    mwFileString name;
};

class gcnHostWriteCommand : public mwFileCommandPlugin<gcnHostWriteCommand> {
public:
    gcnHostWriteCommand(mwFileCallback completion_callback, void* completion_data,
                        mwFile* owning_file, unsigned long long offset_value,
                        const void* source_buffer, u32 write_length,
                        unsigned char write_priority);

    virtual mwFileAsyncResult getResult() const;
    int handleNotStartedState();
    int serviceState(int state)
    {
        switch (state) {
        case 0:
            return handleNotStartedState();
        }
        return mwFileCommandPlugin<gcnHostWriteCommand>::serviceState(state);
    }

private:
    const void* source;
    unsigned long long offset;
    u32 length;
    u32 bytes_written;
    unsigned char priority;
};

class gcnHostFlushCommand : public mwFileCommandPlugin<gcnHostFlushCommand> {
public:
    gcnHostFlushCommand(mwFileCallback completion_callback, void* completion_data,
                        mwFile* owning_file);

    virtual mwFileAsyncResult getResult() const;
    int handleNotStartedState();
    int serviceState(int state)
    {
        switch (state) {
        case 0:
            handleNotStartedState();
            break;
        default:
            return mwFileCommandPlugin<gcnHostFlushCommand>::serviceState(state);
        }
        return 2;
    }
};

class gcnHostCloseCommand : public mwFileCommandPlugin<gcnHostCloseCommand> {
public:
    gcnHostCloseCommand(mwFileCallback completion_callback, void* completion_data,
                        mwFile* owning_file);

    virtual ~gcnHostCloseCommand();
    virtual mwFileAsyncResult getResult() const;
    int handleNotStartedState();
    int serviceState(int state)
    {
        switch (state) {
        case 0:
            handleNotStartedState();
            break;
        default:
            return mwFileCommandPlugin<gcnHostCloseCommand>::serviceState(state);
        }
        return 2;
    }
};

class gcnHostMountPoint : public mwFileDevicePlugin<gcnHostMountPoint, gcnHostOpenCommand> {
public:
    gcnHostMountPoint(const char* mount_name, mwFileServer& server_ref);
    const char* convertPath(const char* path);

private:
    mwFileString full_path;
};

class gcnCDMountPoint
    : public mwFileDevicePlugin<gcnCDMountPoint, mwFileXPOpenCommand<mwFileGCHandle> > {
public:
    gcnCDMountPoint(const char* mount_name, mwFileServer& server_ref);
    const char* convertPath(const char* path);

private:
    mwFileString full_path;
};
}

gcnDriver& gcnGetDriver()
{
    static gcnDriver sDriver;
    return sDriver;
}

void _mwFilePlatformTick()
{
    gcnGetDriver().queryErrorState();
}

int mwFileStringCompareIgnoreCase(const char* left, const char* right)
{
    while (*left != '\0' && *right != '\0') {
        int left_char = std::tolower(*left++);
        int right_char = std::tolower(*right++);

        if (left_char != right_char) {
            return left_char < right_char ? -1 : 1;
        }
    }

    if (*left == '\0' && *right == '\0') {
        return 0;
    }
    if (*left == '\0') {
        return -1;
    }
    return 1;
}

void _mwFilePlatformYieldTimeSlice()
{
    OSYieldThread();
}

int _mwFilePlatformInterlockedIncrement(volatile int& value)
{
    int interrupts = OSDisableInterrupts();
    int result = ++value;
    OSRestoreInterrupts(interrupts);
    return result;
}

int _mwFilePlatformInterlockedDecrement(volatile int& value)
{
    int interrupts = OSDisableInterrupts();
    int result = --value;
    OSRestoreInterrupts(interrupts);
    return result;
}

bool _mwFilePlatformIsInServiceThread()
{
    return gcnGetDriver().isInServiceThread();
}

void _mwFilePlatformEmulateErrors(unsigned char, unsigned short, mwFileError)
{
    _mwFileNoOp("mwFile: WARNING - error emulation on GameCube not supported, use GameCube DVD emulator to emulate errors\n");
}

int _mwFilePlatformInit(_mwFileInitParam* param)
{
    mwFileXPHandle<mwFileGCHandle>::setBufferSize(param->file_handle_tracking_size);
    if (!gcnGetDriver().server.isInitialized()) {
        int error = gcnGetDriver().initialize(param);
        if (error != 0) {
            return error;
        }
    }
    return 0;
}

void _mwFilePlatformEnumerateProfileData(void (*)(_mwFileProfileData*, void*), void*)
{
}

mwFileMutex::mwFileMutex()
{
    OSInitMutex(this);
}

mwFileMutex::~mwFileMutex()
{
}

void mwFileMutex::lock()
{
    OSLockMutex(this);
}

void mwFileMutex::unlock()
{
    OSUnlockMutex(this);
}

mwFileEvent::mwFileEvent() : signaled(false)
{
    OSInitMutex(&mutex);
    OSInitCond(&condition);
}

mwFileEvent::~mwFileEvent()
{
}

void mwFileEvent::set()
{
    OSLockMutex(&mutex);
    signaled = true;
    OSUnlockMutex(&mutex);
    OSSignalCond(&condition);
}

void mwFileEvent::reset()
{
    OSLockMutex(&mutex);
    signaled = false;
    OSUnlockMutex(&mutex);
}

void mwFileEvent::wait()
{
    OSLockMutex(&mutex);
    while (!signaled) {
        OSWaitCond(&condition, &mutex);
    }
    OSUnlockMutex(&mutex);
}

mwFileCondition::mwFileCondition()
{
    OSInitCond(this);
}

mwFileCondition::~mwFileCondition()
{
}

void mwFileCondition::signal()
{
    OSSignalCond(this);
}

void mwFileCondition::wait(mwFileMutex& mutex)
{
    OSWaitCond(this, &mutex);
}

mwFileGCReadUnbufferedCommand::mwFileGCReadUnbufferedCommand(
    mwFileCallback completion_callback, void* completion_data, mwFile* owning_file,
    unsigned long long offset, void* buffer, u32 length, unsigned char priority)
    : mwFileXPReadUnbufferedCommand<mwFileGCReadUnbufferedCommand, mwFileGCHandle>(
          completion_callback, completion_data, owning_file, offset, buffer, length, priority)
{
}

mwFileGCReadBufferedCommand::mwFileGCReadBufferedCommand(
    mwFileCallback completion_callback, void* completion_data, mwFile* owning_file,
    unsigned long long offset, void* buffer, u32 length, unsigned char priority)
    : mwFileXPReadBufferedCommand<mwFileGCReadBufferedCommand, mwFileGCHandle>(
          completion_callback, completion_data, owning_file, offset, buffer, length, priority)
{
}

mwFileGCHandle::mwFileGCHandle(mwFileMountPoint& mount_point, u32 open_flags)
    : mwFileXPHandle<mwFileGCHandle>(mount_point, open_flags), entry_number(-1)
{
    memset(file_info, 0, sizeof(file_info));
    memset(open_counts, 0, sizeof(open_counts));
}

mwFileGCHandle::~mwFileGCHandle()
{
    OSGetCurrentThread();
}

u32 mwFileGCHandle::getReadAlign()
{
    return 32;
}

u32 mwFileGCHandle::getFileAlign()
{
    return 4;
}

int mwFileGCHandle::nativeOpen(const char* path, u32 open_flags)
{
    if ((open_flags & 2) != 0) {
        _mwFileNoOp("mwFile - ERROR - trying to open file on DVD for write - %s", path);
        return -24;
    }

    entry_number = DVDConvertPathToEntrynum(path);
    if (entry_number == -1) {
        return -18;
    }
    if (openFileHandle(1)) {
        size = handle(1, 0)->length;
        field_0x18 = handle(1, 0)->start_address >> 11;
        return 0;
    }
    return -18;
}

int mwFileGCHandle::nativeClose()
{
    for (unsigned short i = 0; i < 3; i++) {
        if (open_counts[i] != 0) {
            DVDClose(&file_info[i]);
            --open_counts[i];
        }
    }
    return 0;
}

bool mwFileGCHandle::openFileHandle(unsigned char index)
{
    if (isOpen(index)) {
        return true;
    }
    if (DVDFastOpen(entry_number, &file_info[index])) {
        ++open_counts[index];
        return true;
    }
    return false;
}

DVDFileInfo* mwFileGCHandle::handle(unsigned char priority, int** open_count)
{
    if (open_counts[priority & 3] == 0) {
        if (!openFileHandle(priority & 3)) {
            return 0;
        }
    }
    if (open_count != 0) {
        *open_count = &open_counts[priority & 3];
    }
    return &file_info[priority & 3];
}

int mwFileGCHandle::startCloseFileCommand(mwFileCommand*& command,
                                          mwFileCallback completion_callback,
                                          void* completion_data)
{
    command = new (MW_TARGET_MEM_ALIGN_32, "mwFile close command")
        mwFileGCCloseCommand(completion_callback, completion_data, this);
    return addCommand(command, 1);
}

int mwFileGCHandle::startReadFileCommand(mwFileCommand*& command, unsigned long long offset,
                                         void* buffer, u32 length,
                                         unsigned char priority,
                                         mwFileCallback completion_callback,
                                         void* completion_data)
{
    bool aligned = false;

    if (offset == mwRoundUp(offset, 4) && length == mwRoundUp(length, 32) &&
        (uptr)buffer == mwRoundUp((uptr)buffer, 32)) {
        aligned = true;
    }
    bool unbuffered = aligned;
    if (aligned && (uptr)buffer >= 0x7E000000 && (uptr)buffer < 0x80000000) {
        unbuffered = false;
    }

    if (unbuffered) {
        command = new (MW_TARGET_MEM_ALIGN_32, "mwFile unbuffered read command")
            mwFileGCReadUnbufferedCommand(completion_callback, completion_data, this, offset,
                                          buffer, length, priority);
    } else {
        _mwFileNoOp("mwFile: PERFORMANCE - buffered read (file: %s, offset: %d, size: %d)\n", getDebugName(), (int)offset, length);
        command = new (MW_TARGET_MEM_ALIGN_32, "mwFile buffered read command")
            mwFileGCReadBufferedCommand(completion_callback, completion_data, this, offset,
                                        buffer, length, priority);
    }
    return addCommand(command, priority);
}

int mwFileGCHandle::startWriteFileCommand(mwFileCommand*& command, unsigned long long offset,
                                          const void* buffer, u32 length,
                                          unsigned char priority,
                                          mwFileCallback completion_callback,
                                          void* completion_data)
{
    command = new (MW_TARGET_MEM_ALIGN_32, "mwFile write command")
        mwFileNotSupportedCommand(completion_callback, completion_data, this);
    return addCommand(command, priority);
}

int mwFileGCHandle::startFlushFileCommand(mwFileCommand*& command,
                                          mwFileCallback completion_callback,
                                          void* completion_data)
{
    command = new (MW_TARGET_MEM_ALIGN_32, "mwFile flush command")
        mwFileNotSupportedCommand(completion_callback, completion_data, this);
    return addCommand(command, 1);
}

gcnDriver::gcnDriver() : service_stack(0), wakeup_stack(0), initialized(false)
{
}

gcnDriver::~gcnDriver()
{
    shutdown();
    if (wakeup_stack != 0) {
        mwFileMultithreadedMemTraits::deallocate(wakeup_stack);
        wakeup_stack = 0;
    }
    if (service_stack != 0) {
        mwFileMultithreadedMemTraits::deallocate(service_stack);
        service_stack = 0;
    }
}

int gcnDriver::initialize(_mwFileInitParam* param)
{
    if (initialized) {
        return 0;
    }

    OSInitMessageQueue(&wakeup_queue, wakeup_messages, 32);

    if (wakeup_stack == 0) {
        if (!mwFileMemAlloc(wakeup_stack, 0x800, MW_TARGET_MEM_ALIGN_BUFFER,
                            "Wakeup thread stack")) {
            _mwFileNoOp("mwFile: Couldn't allocate wakeup thread stack\n");
            return -10;
        }
    }
    if (!OSCreateThread(&wakeup_thread, wakeupThreadThunk, this, wakeup_stack + 0x800, 0x800, 9,
                        1)) {
        _mwFileNoOp("mwFile: couldn't create command wakeup thread\n");
        return -1;
    }
    OSResumeThread(&wakeup_thread);

    if (service_stack == 0) {
        if (!mwFileMemAlloc(service_stack, 0x2000, MW_TARGET_MEM_ALIGN_BUFFER,
                            "Service thread stack")) {
            _mwFileNoOp("mwFile: Couldn't allocate service thread stack\n");
            return -10;
        }
    }
    if (!OSCreateThread(&service_thread, serviceThreadThunk, 0, service_stack + 0x2000, 0x2000,
                        10, 1)) {
        _mwFileNoOp("mwFile: couldn't create command service thread\n");
        return -1;
    }
    OSResumeThread(&service_thread);

    if (!server.isInitialized()) {
        int error = server.initialize(param->max_commands);
        if (error != 0) {
            return error;
        }
        error = mwFileRegisterFileServer(server);
        if (error != 0) {
            return error;
        }
    }

    mwFileMountPoint* cd_mount = new (MW_TARGET_MEM_ALIGN_32, "gcn cdrom mount point")
        gcnCDMountPoint("cdrom", server);
    if (cd_mount == 0) {
        return -10;
    }
    int error = mwFileMountTable::get().addMountPoint(cd_mount);
    if (error != 0) {
        delete cd_mount;
        return error;
    }
    cd_mount->lock();

    mwFileMountPoint* host_mount =
        new (MW_TARGET_MEM_ALIGN_32, "gcn host mount point")
            gcnHostMountPoint("host", server);
    if (host_mount == 0) {
        return -10;
    }
    error = mwFileMountTable::get().addMountPoint(host_mount);
    if (error != 0) {
        delete host_mount;
        return error;
    }
    host_mount->lock();

    initialized = true;
    return 0;
}

void gcnDriver::shutdown()
{
    if (initialized) {
        OSJoinThread(&service_thread, 0);
        unlockAndUnmount("host");
        unlockAndUnmount("cdrom");
        mwFileUnregisterFileServer(server);
        if (server.isInitialized()) {
            server.shutdown();
        }
        OSJamMessage(&wakeup_queue, 0, 1);
        OSJoinThread(&wakeup_thread, 0);
        initialized = false;
    }
}

void gcnDriver::unlockAndUnmount(const char* mount)
{
    mwFileMountPoint* mount_point;

    if (mwFileMountTable::get().getMountPointFromName(mount_point, mount) == 0) {
        mount_point->unlock();
        mwFileUnmount(mount);
    }
}

void gcnDriver::wakeupCommand(mwFileCommand* command)
{
    if (!OSSendMessage(&wakeup_queue, command, 0)) {
        _mwFileNoOp("mwFile: ERROR - could not wakeup file command!\n");
    }
}

void gcnDriver::wakeupThread()
{
    mwFileCommand* command;

    for (;;) {
        OSReceiveMessage(&wakeup_queue, reinterpret_cast<OSMessage*>(&command), 1);
        if (command == 0) {
            break;
        }
        command->wakeup();
    }
}

void* gcnDriver::wakeupThreadThunk(void* argument)
{
    gcnDriver* driver = static_cast<gcnDriver*>(argument);
    driver->wakeupThread();
    return 0;
}

void* gcnDriver::serviceThreadThunk(void*)
{
    _mwFileServiceThread();
    return 0;
}

bool gcnDriver::isInServiceThread() const
{
    return OSGetCurrentThread() == &service_thread;
}

namespace {
gcnHostOpenCommand::gcnHostOpenCommand(mwFileCallback completion_callback,
                                       void* completion_data, const mwFileString& path,
                                       u32 open_flags,
                                       gcnHostMountPoint& mount_point)
    : mwFileCommandPlugin<gcnHostOpenCommand>(completion_callback, completion_data, 0),
      name(path)
{
    gcnHostFileHandle* handle = new (MW_TARGET_MEM_ALIGN_32, "GCN host file handle")
        gcnHostFileHandle(mount_point, path, open_flags);
    file = handle;
}

gcnHostOpenCommand::~gcnHostOpenCommand()
{
    if (error != 0) {
        delete file;
        file = 0;
    }
}

int gcnHostOpenCommand::handleNotStartedState()
{
    if (file == 0) {
        error = -10;
        return 2;
    }

    const char* path = name.data();
    error = static_cast<gcnHostFileHandle*>(file)->open(path);
    return 2;
}

mwFileAsyncResult gcnHostOpenCommand::getResult() const
{
    mwFileAsyncResult result;
    mwFileAsyncResult* r = &result;
    r->value.file = error == 0 ? file : 0;
    r->error = error;
    return result;
}

gcnHostWriteCommand::gcnHostWriteCommand(mwFileCallback completion_callback,
                                         void* completion_data, mwFile* owning_file,
                                         unsigned long long offset_value,
                                         const void* source_buffer, u32 write_length,
                                         unsigned char write_priority)
    : mwFileCommandPlugin<gcnHostWriteCommand>(completion_callback, completion_data, owning_file),
      source(source_buffer),
      offset(offset_value),
      length(write_length),
      priority(write_priority)
{
}

int gcnHostWriteCommand::handleNotStartedState()
{
    gcnHostFileHandle* handle = static_cast<gcnHostFileHandle*>(file);
    if (offset != (u32)ftell(handle->host_file)) {
        u32 seek_result = fseek(handle->host_file,
                                          (u32)(offset & 0x7FFFFFFF), 0);
        if (seek_result != (u32)(offset & 0x7FFFFFFF)) {
            error = -9;
            return 2;
        }
    }
    bytes_written = fwrite(source, 1, length, handle->host_file);
    if (offset + bytes_written > handle->getSize()) {
        handle->updateSize(offset + bytes_written);
    }
    error = 0;
    return 2;
}

mwFileAsyncResult gcnHostWriteCommand::getResult() const
{
    mwFileAsyncResult result;
    result.error = error;
    result.value.bytes = bytes_written;
    return result;
}

gcnHostFlushCommand::gcnHostFlushCommand(mwFileCallback completion_callback,
                                         void* completion_data, mwFile* owning_file)
    : mwFileCommandPlugin<gcnHostFlushCommand>(completion_callback, completion_data, owning_file)
{
}

int gcnHostFlushCommand::handleNotStartedState()
{
    fflush(static_cast<gcnHostFileHandle*>(getFile())->host_file);
    error = 0;
    return 2;
}

mwFileAsyncResult gcnHostFlushCommand::getResult() const
{
    mwFileAsyncResult result;
    result.error = error;
    result.value.bytes = error;
    return result;
}

gcnHostCloseCommand::gcnHostCloseCommand(mwFileCallback completion_callback,
                                         void* completion_data, mwFile* owning_file)
    : mwFileCommandPlugin<gcnHostCloseCommand>(completion_callback, completion_data, owning_file)
{
}

gcnHostCloseCommand::~gcnHostCloseCommand()
{
    delete file;
    file = 0;
}

int gcnHostCloseCommand::handleNotStartedState()
{
    static_cast<gcnHostFileHandle*>(file)->close();
    error = 0;
    return 2;
}

mwFileAsyncResult gcnHostCloseCommand::getResult() const
{
    mwFileAsyncResult result;
    result.value.bytes = error;
    result.error = error;
    return result;
}

gcnHostFileHandle::gcnHostFileHandle(gcnHostMountPoint& mount_point, const mwFileString& path,
                                     u32 open_flags)
    : mwFileHandlePlugin<gcnHostFileTraits>(mount_point, open_flags), host_file(0)
{
    setDebugName(path.data());
}

gcnHostFileHandle::~gcnHostFileHandle()
{
}

int gcnHostFileHandle::open(const char* path)
{
    u32 open_flags = getFlags();
    char type;
    char plus = 0;

    if ((open_flags & 2) != 0) {
        if ((open_flags & 4) != 0) {
            type = 'a';
            if ((open_flags & 1) != 0) {
                plus = '+';
            }
        } else if ((open_flags & 8) != 0) {
            type = 'w';
            if ((open_flags & 1) != 0) {
                plus = '+';
            }
        }
    } else {
        _mwFileNoOp("mwFile: ERROR - reading on /host not supported on GameCube, only writing... while opening file %s\n", path);
        return -13;
    }

    char mode[4];
    mode[0] = type;
    mode[1] = 'b';
    mode[2] = plus;
    mode[3] = '\0';
    host_file = fopen(path, mode);
    if (host_file == 0) {
        return -18;
    } else {
        long position = ftell(host_file);
        fseek(host_file, 0, 2);
        setSize(ftell(host_file));
        fseek(host_file, position, 0);
        return 0;
    }
}

int gcnHostFileHandle::close()
{
    if (host_file != 0) {
        fclose(host_file);
        host_file = 0;
    }
    return 0;
}

gcnHostMountPoint::gcnHostMountPoint(const char* mount_name, mwFileServer& server_ref)
    : mwFileDevicePlugin<gcnHostMountPoint, gcnHostOpenCommand>(mount_name, server_ref)
{
    full_path.reserve(0x200);
}

const char* gcnHostMountPoint::convertPath(const char* path)
{
    full_path = "/";
    full_path.append(path);
    std::replace(full_path.begin(), full_path.end(), '\\', '/');
    return full_path.data();
}

gcnCDMountPoint::gcnCDMountPoint(const char* mount_name, mwFileServer& server_ref)
    : mwFileDevicePlugin<gcnCDMountPoint, mwFileXPOpenCommand<mwFileGCHandle> >(mount_name,
                                                                               server_ref)
{
    full_path.reserve(0x200);
}

const char* gcnCDMountPoint::convertPath(const char* path)
{
    full_path = "/";
    full_path.append(path);
    std::replace(full_path.begin(), full_path.end(), '\\', '/');
    return full_path.data();
}

}

void mwFileGCServer::queryErrorState()
{
    mwFileMutexLock lock(mutex);

    for (unsigned char i = 0; i <= 2; i++) {
        mwFileCommand* command = active[i];
        if (command != 0) {
            void* queried_object;
            mwFileGCErrorState* state;
            if (command->isA(&mwFileClassTypeInfo<mwFileGCErrorState>::sTypeInfo,
                             queried_object)) {
                state = static_cast<mwFileGCErrorState*>(queried_object);
            } else {
                state = 0;
            }
            if (state != 0) {
                state->queryErrorState();
            }
        }
    }
}
