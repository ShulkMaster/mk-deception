#ifndef MW_MWFILEPLUGIN_H
#define MW_MWFILEPLUGIN_H

#include "mw/mwFileCommand.h"
#include "mw/mwFileHandle.h"
#include "mw/mwFileMount.h"
#include "mslcpp/string.h"
#include "runtime/cstring.h"

typedef std::basic_string<char, std::char_traits<char>, mwFileMemAllocator<char, 3> > mwFileString;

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
    bool hasReferences() const { return reference_count > 0 ? true : false; }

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

};

#include "mw/mwFilePluginImpl.h"

#endif
