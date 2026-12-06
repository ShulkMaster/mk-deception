#ifndef MW_MWFILEGCPLATFORM_H
#define MW_MWFILEGCPLATFORM_H

#include "mw/mwFileXPCommand.h"
#include "mw/mwFileServer.h"

class mwFileGCHandle : public mwFileXPHandle<mwFileGCHandle> {
public:
    mwFileGCHandle(mwFileMountPoint&, u32);
    virtual ~mwFileGCHandle();
    virtual int startCloseFileCommand(mwFileCommand*&, mwFileCallback, void*);
    virtual int startReadFileCommand(mwFileCommand*&, unsigned long long, void*,
                                     u32, unsigned char, mwFileCallback,
                                     void*);
    virtual int startWriteFileCommand(mwFileCommand*&, unsigned long long, const void*,
                                      u32, unsigned char, mwFileCallback,
                                      void*);
    virtual int startFlushFileCommand(mwFileCommand*&, mwFileCallback, void*);
    virtual u32 getReadAlign();
    virtual u32 getFileAlign();

    int nativeOpen(const char* path, u32 open_flags);
    DVDFileInfo* handle(unsigned char priority, int** open_count);

    bool openFileHandle(unsigned char index);
    int nativeClose();
    bool isOpen(unsigned char index) const { return open_counts[index] != 0; }

private:
    s32 entry_number;
    u32 field_0x4c;
    DVDFileInfo file_info[3];
    u32 field_0x104;
    int open_counts[3];
};

class mwFileGCServer : public mwFileServerQueued {
public:
    void queryErrorState();
};

class gcnDriver {
public:
    gcnDriver();
    ~gcnDriver();

    bool isInServiceThread() const;
    static void* serviceThreadThunk(void*);
    static void* wakeupThreadThunk(void*);
    void wakeupThread();
    void wakeupCommand(mwFileCommand* command);
    static void unlockAndUnmount(const char* mount);

    int initialize(_mwFileInitParam* param);
    void shutdown();
    void queryErrorState() { server.queryErrorState(); }

    mwFileGCServer server;
    OSThread service_thread;
    unsigned char* service_stack;
    OSThread wakeup_thread;
    unsigned char* wakeup_stack;
    OSMessageQueue wakeup_queue;
    OSMessage wakeup_messages[32];
    bool initialized;
};

extern gcnDriver& gcnGetDriver();

#include "mw/mwFileGCIOMixIn.h"

class mwFileGCCloseCommand : public mwFileXPCloseCommand<mwFileGCCloseCommand, mwFileGCHandle>,
                             public mwFileGCIOMixIn<mwFileGCCloseCommand> {
public:
    mwFileGCCloseCommand(mwFileCallback completion_callback, void* completion_data,
                         mwFile* owning_file)
        : mwFileXPCloseCommand<mwFileGCCloseCommand, mwFileGCHandle>(
              completion_callback, completion_data, owning_file)
    {
    }

    virtual unsigned char isA(mwFileTypeInfo* type, const void*& object) const
    {
        if (type == &mwFileClassTypeInfo<mwFileGCErrorState>::sTypeInfo) {
            object = static_cast<const mwFileGCErrorState*>(this);
            return true;
        }
        if (mwFileQueryable::isA(type, object)) {
            return true;
        }
        object = 0;
        return false;
    }
};

class mwFileGCReadUnbufferedCommand
    : public mwFileXPReadUnbufferedCommand<mwFileGCReadUnbufferedCommand, mwFileGCHandle>,
      public mwFileGCIOMixIn<mwFileGCReadUnbufferedCommand> {
public:
    mwFileGCReadUnbufferedCommand(mwFileCallback completion_callback, void* completion_data,
                                  mwFile* owning_file, unsigned long long offset,
                                  void* buffer, u32 length, unsigned char priority);

    virtual unsigned char isA(mwFileTypeInfo* type, const void*& object) const
    {
        if (type == &mwFileClassTypeInfo<mwFileGCErrorState>::sTypeInfo) {
            object = static_cast<const mwFileGCErrorState*>(this);
            return true;
        }
        if (mwFileXPReadUnbufferedCommand<mwFileGCReadUnbufferedCommand, mwFileGCHandle>::isA(
                type, object)) {
            return true;
        }
        object = 0;
        return false;
    }
};

class mwFileGCReadBufferedCommand
    : public mwFileXPReadBufferedCommand<mwFileGCReadBufferedCommand, mwFileGCHandle>,
      public mwFileGCIOMixIn<mwFileGCReadBufferedCommand> {
public:
    mwFileGCReadBufferedCommand(mwFileCallback completion_callback, void* completion_data,
                                mwFile* owning_file, unsigned long long offset,
                                void* buffer, u32 length, unsigned char priority);

    virtual unsigned char isA(mwFileTypeInfo* type, const void*& object) const
    {
        if (type == &mwFileClassTypeInfo<mwFileGCErrorState>::sTypeInfo) {
            object = static_cast<const mwFileGCErrorState*>(this);
            return true;
        }
        if (mwFileXPReadBufferedCommand<mwFileGCReadBufferedCommand, mwFileGCHandle>::isA(
                type, object)) {
            return true;
        }
        object = 0;
        return false;
    }
};

#endif
