#ifndef MW_MWFILEPLUGIN_H
#define MW_MWFILEPLUGIN_H

#include "mw/mwFileCommand.h"
#include "mw/mwFileHandle.h"
#include "mw/mwFileMount.h"
#include "mslcpp/string.h"
#include "runtime/cstring.h"

typedef std::basic_string<char, std::char_traits<char>, mwFileMemAllocator<char, 3> > mwFileString;

class mwFileCommandPluginBase : public mwFileCommand {
public:
    mwFileCommandPluginBase(mwFileCallback completion_callback, void* completion_data,
                            mwFile* owning_file);

    virtual unsigned char isCompleted(mwFileAsyncResult& result) const;
    virtual unsigned char isAborted() const;
    virtual mwFileAsyncResult waitForCompletion() const;
    virtual int abort();
    virtual int service() = 0;
    virtual void serviceCallback();
    virtual void deleteSelf();
    virtual int close();
    virtual mwFileAsyncResult getResult() const = 0;
    virtual ~mwFileCommandPluginBase() {}

    int handleSignalState();

protected:
    unsigned char aborted;
    volatile int signal_state;
};

template <class T>
class mwFileCommandPlugin : public mwFileCommandPluginBase {
public:
    mwFileCommandPlugin(mwFileCallback completion_callback, void* completion_data,
                        mwFile* owning_file)
        : mwFileCommandPluginBase(completion_callback, completion_data, owning_file)
    {
    }

    virtual int service()
    {
        int state = signal_state;
        int previous;
        bool finished;

        do {
            previous = state;
            state = static_cast<T*>(this)->serviceState(previous);
            finished = true;
            bool unchanged = state == 4 || state == previous;
            if (!unchanged && hasReferences()) {
                finished = false;
            }
        } while (!finished);

        signal_state = state;
        if (state == 4) {
            return 2;
        }
        return hasReferences();
    }

    int serviceState(int state)
    {
        if (state == 2) {
            state = static_cast<T*>(this)->handleSignalState();
        }
        return state;
    }

protected:
    bool hasReferences() const { return reference_count > 0 ? true : false; }
};

template <class T, class OpenCommand>
class mwFileMountPointPlugin : public mwFileMountPoint {
public:
    mwFileMountPointPlugin(const char* mount_name, mwFileServer& server_ref);
    virtual ~mwFileMountPointPlugin();
    virtual int startOpenFileCommand(mwFileCommand*& command, const char* path, u32 open_flags,
                                     mwFileCallback completion_callback, void* completion_data);
    virtual int convertToPlatformPath(char* buffer, const char* path, u32 size, u32& required);
    virtual const char* getInternalPath() const;
    virtual mwFileServer& getServer() { return server; }

protected:
    mwFileMutex mutex;
    char internal_path[36];
    mwFileServer& server;
};

template <class T, class OpenCommand>
mwFileMountPointPlugin<T, OpenCommand>::~mwFileMountPointPlugin()
{
}

template <class T, class OpenCommand>
class mwFileDevicePlugin : public mwFileMountPointPlugin<T, OpenCommand>, public mwFileDevice {
public:
    mwFileDevicePlugin(const char* mount_name, mwFileServer& server_ref);
    virtual ~mwFileDevicePlugin();
    virtual unsigned char isA(mwFileTypeInfo* type, const void*& object) const
    {
        if (type == &mwFileClassTypeInfo<mwFileDevice>::sTypeInfo) {
            object = static_cast<const mwFileDevice*>(this);
            return true;
        }
        if (mwFileQueryable::isA(type, object)) {
            return true;
        }
        object = 0;
        return false;
    }
    virtual void setErrorCallback(mwFileErrorCallback callback, void* callback_data);
    virtual void reportError(mwFileError error, mwFileCommand* command);
    virtual void revokeError(mwFileCommand* command);
};

template <class T, class OpenCommand>
mwFileDevicePlugin<T, OpenCommand>::~mwFileDevicePlugin()
{
}

template <class Traits>
class mwFileHandlePlugin : public mwFile {
public:
    mwFileHandlePlugin(mwFileMountPoint& mount_point, u32 open_flags);
    virtual ~mwFileHandlePlugin();
    virtual int startCloseFileCommand(mwFileCommand*& command, mwFileCallback completion_callback,
                                      void* completion_data);
    virtual int startWriteFileCommand(mwFileCommand*& command, unsigned long long offset,
                                      const void* buffer, u32 length, unsigned char priority,
                                      mwFileCallback completion_callback, void* completion_data);
    virtual int startFlushFileCommand(mwFileCommand*& command, mwFileCallback completion_callback,
                                      void* completion_data);
    virtual int startReadFileCommand(mwFileCommand*& command, unsigned long long offset,
                                     void* buffer, u32 length, unsigned char priority,
                                     mwFileCallback completion_callback, void* completion_data);
};

template <class Traits>
mwFileHandlePlugin<Traits>::~mwFileHandlePlugin()
{
}

template <class T, class OpenCommand>
mwFileMountPointPlugin<T, OpenCommand>::mwFileMountPointPlugin(const char* mount_name,
                                                               mwFileServer& server_ref)
    : mwFileMountPoint(mount_name),
      server(server_ref)
{
    strcpy(internal_path, "/");
    strcat(internal_path, mount_name);
    strcat(internal_path, "/");
}

template <class T, class OpenCommand>
int mwFileMountPointPlugin<T, OpenCommand>::startOpenFileCommand(
    mwFileCommand*& command, const char* path, u32 open_flags,
    mwFileCallback completion_callback, void* completion_data)
{
    {
        mwFileMutexLock lock(mutex);
        const char* converted = static_cast<T*>(this)->convertPath(path);
        if (converted == 0) {
            return -15;
        }
        command = new (MW_TARGET_MEM_ALIGN_32, "mwFile open command")
            OpenCommand(completion_callback, completion_data, mwFileString(converted),
                        open_flags, *static_cast<T*>(this));
        if (command == 0) {
            return -10;
        }
    }

    int error = getServer().addCommand(command, 1);
    if (error != 0) {
        delete command;
        command = 0;
    }
    return error;
}

template <class T, class OpenCommand>
int mwFileMountPointPlugin<T, OpenCommand>::convertToPlatformPath(
    char* buffer, const char* path, u32 size, u32& required)
{
    mwFileMutexLock lock(mutex);
    const char* converted = static_cast<T*>(this)->convertPath(path);
    if (converted == 0) {
        return -15;
    }
    required = strlen(converted) + 1;
    if (size >= required) {
        if (buffer != 0) {
            strcpy(buffer, converted);
        }
        return 0;
    }
    return -26;
}

template <class T, class OpenCommand>
const char* mwFileMountPointPlugin<T, OpenCommand>::getInternalPath() const
{
    return internal_path;
}

template <class T, class OpenCommand>
mwFileDevicePlugin<T, OpenCommand>::mwFileDevicePlugin(const char* mount_name,
                                                       mwFileServer& server_ref)
    : mwFileMountPointPlugin<T, OpenCommand>(mount_name, server_ref)
{
    error_callback = 0;
    error_callback_data = 0;
    error_count = -1;
}

template <class T, class OpenCommand>
void mwFileDevicePlugin<T, OpenCommand>::setErrorCallback(mwFileErrorCallback callback,
                                                          void* callback_data)
{
    error_callback = callback;
    error_callback_data = callback_data;
}

template <class T, class OpenCommand>
void mwFileDevicePlugin<T, OpenCommand>::reportError(mwFileError error, mwFileCommand* command)
{
    int enabled = OSDisableInterrupts();
    int count = ++error_count;
    OSRestoreInterrupts(enabled);
    if (count == 0 && error_callback != 0) {
        mwFileDevice::Callback callback;
        callback.function = error_callback;
        callback.callback_data = error_callback_data;
        callback.state = MWFILE_ERROR_STATE_RAISED;
        callback.error = error;
        callback.path = this->getName();
        callback.command = command;
        mwFileDevice::queueErrorCallback(callback);
    }
}

template <class T, class OpenCommand>
void mwFileDevicePlugin<T, OpenCommand>::revokeError(mwFileCommand* command)
{
    int enabled = OSDisableInterrupts();
    int count = --error_count;
    OSRestoreInterrupts(enabled);
    if (count == -1 && error_callback != 0) {
        mwFileDevice::Callback callback;
        callback.function = error_callback;
        callback.callback_data = error_callback_data;
        callback.state = MWFILE_ERROR_STATE_CLEARED;
        callback.error = MWFILE_ERROR_NONE;
        callback.path = this->getName();
        callback.command = command;
        mwFileDevice::queueErrorCallback(callback);
    }
}

template <class Traits>
mwFileHandlePlugin<Traits>::mwFileHandlePlugin(mwFileMountPoint& mount_point,
                                               u32 open_flags)
    : mwFile(mount_point, open_flags)
{
}

template <class Traits>
int mwFileHandlePlugin<Traits>::startCloseFileCommand(mwFileCommand*& command,
                                                      mwFileCallback completion_callback,
                                                      void* completion_data)
{
    typedef typename Traits::CloseCommand CloseCommand;
    command = new (MW_TARGET_MEM_ALIGN_32, "mwFile close command")
        CloseCommand(completion_callback, completion_data, this);
    return addCommand(command, 1);
}

template <class Traits>
int mwFileHandlePlugin<Traits>::startWriteFileCommand(mwFileCommand*& command,
                                                      unsigned long long offset,
                                                      const void* buffer, u32 length,
                                                      unsigned char priority,
                                                      mwFileCallback completion_callback,
                                                      void* completion_data)
{
    typedef typename Traits::WriteCommand WriteCommand;
    command = new (MW_TARGET_MEM_ALIGN_32, "mwFile write command")
        WriteCommand(completion_callback, completion_data, this, offset, buffer, length,
                     priority);
    return addCommand(command, priority);
}

template <class Traits>
int mwFileHandlePlugin<Traits>::startFlushFileCommand(mwFileCommand*& command,
                                                      mwFileCallback completion_callback,
                                                      void* completion_data)
{
    typedef typename Traits::FlushCommand FlushCommand;
    command = new (MW_TARGET_MEM_ALIGN_32, "mwFile flush command")
        FlushCommand(completion_callback, completion_data, this);
    return addCommand(command, 1);
}

template <class Traits>
int mwFileHandlePlugin<Traits>::startReadFileCommand(mwFileCommand*& command,
                                                     unsigned long long offset, void* buffer,
                                                     u32 length,
                                                     unsigned char priority,
                                                     mwFileCallback completion_callback,
                                                     void* completion_data)
{
    typedef typename Traits::ReadCommand ReadCommand;
    command = new (MW_TARGET_MEM_ALIGN_32, "mwFile read command")
        ReadCommand(completion_callback, completion_data, this);
    return addCommand(command, priority);
}

#endif
