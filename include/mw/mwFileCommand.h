#ifndef MW_MWFILECOMMAND_H
#define MW_MWFILECOMMAND_H

#include "mw/mwFilePriv.h"

class mwFileCommand : public mwFileQueryable {
public:
    mwFileCommand(mwFileCallback completion_callback, void* completion_data,
                  mwFile* owning_file);
    virtual ~mwFileCommand();

    virtual unsigned char isCompleted(mwFileAsyncResult& result) const = 0;
    virtual unsigned char isAborted() const = 0;
    virtual mwFileAsyncResult waitForCompletion() const = 0;
    virtual int abort() = 0;
    virtual int service() = 0;
    virtual void serviceCallback() = 0;
    virtual void deleteSelf() = 0;
    virtual int close() = 0;

    void serviceCallbackAndPendingDelete();
    void wakeup();
    void handleCompletion(mwFileAsyncResult result);
    int getError() const;

    mwFile* getFile() const { return file; }

    static void* operator new(size_t size, mwTargetMemAlign alignment, const char* name)
    {
        return mwFileMultithreadedMemTraits::allocate(size, alignment, name);
    }

    static void operator delete(void* object)
    {
        if (object != 0) {
            mwFileMultithreadedMemTraits::deallocate(object);
        }
    }

    static unsigned short sRetries;

protected:
    mwFile* file;
    int error;
    unsigned char callback_depth;
    unsigned char pending_delete;
    volatile int reference_count;
    mwFileServer* server;
    mwFileCallback callback;
    void* callback_data;

    friend class mwFileServerQueued;
    friend class mwFileServerNotQueued;
};

class mwFileCommandProgress {
public:
    virtual ~mwFileCommandProgress() {}
    virtual int getProgressBytes(u32& bytes) = 0;
};

template <u32 ResultValue, int ResultError>
class mwFileFailCommand : public mwFileCommand {
public:
    mwFileFailCommand(mwFileCallback completion_callback, void* completion_data,
                      mwFile* owning_file)
        : mwFileCommand(completion_callback, completion_data, owning_file), completed(false)
    {
    }

    mwFileFailCommand(mwFileCallback completion_callback, void* completion_data,
                      mwFile* owning_file, unsigned long long, void*, u32, unsigned char)
        : mwFileCommand(completion_callback, completion_data, owning_file), completed(false)
    {
    }

    virtual ~mwFileFailCommand() {}

    virtual unsigned char isCompleted(mwFileAsyncResult& result) const
    {
        result.value.bytes = ResultValue;
        result.error = ResultError;
        return completed;
    }

    virtual unsigned char isAborted() const { return 0; }

    virtual mwFileAsyncResult waitForCompletion() const
    {
        mwFileAsyncResult result;
        while (!isCompleted(result)) {
            mwFileTick();
        }
        return result;
    }

    virtual int abort() { return 0; }
    virtual int service() { return 2; }

    virtual void serviceCallback()
    {
        completed = true;
        handleCompletion(waitForCompletion());
    }

    virtual void deleteSelf()
    {
        if (!completed || callback_depth != 0) {
            pending_delete = 1;
        } else {
            close();
            delete this;
        }
    }

    virtual int close() { return 0; }

private:
    bool completed;
};

typedef mwFileFailCommand<0, -13> mwFileNotSupportedCommand;

#endif
