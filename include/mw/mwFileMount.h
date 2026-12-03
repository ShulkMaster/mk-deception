#ifndef MW_MWFILEMOUNT_H
#define MW_MWFILEMOUNT_H

#include "mw/mwFilePriv.h"

class mwFileMountPoint : public mwFileQueryable {
public:
    mwFileMountPoint(const char* mount_name);
    mwFileMountPoint(const char* first, const char* last);
    virtual ~mwFileMountPoint();
    virtual int startOpenFileCommand(mwFileCommand*& command, const char* path, u32 flags,
                                     mwFileCallback callback, void* callback_data) = 0;
    virtual int convertToPlatformPath(char* buffer, const char* path, u32 size,
                                      u32& required) = 0;
    virtual const char* getInternalPath() const = 0;
    virtual mwFileServer& getServer() = 0;

    const char* getName() const { return name; }
    volatile int& referenceCount() { return mount_count; }
    void lock() { _mwFilePlatformInterlockedIncrement(mount_count); }
    void unlock() { _mwFilePlatformInterlockedDecrement(mount_count); }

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

protected:
    char name[36];
    volatile int mount_count;

    friend class mwFileMountTable;
};

template <class T>
struct pointer_less {
    pointer_less() {}
    bool operator()(const T* a, const T* b) const
    {
        return mwFileStringCompareIgnoreCase(a->getName(), b->getName()) < 0;
    }
};

class mwFileMountTable {
public:
    mwFileMountTable();
    ~mwFileMountTable();

    static mwFileMountTable& get();
    static int initialize();

    static void* operator new(size_t size, mwTargetMemAlign alignment, const char* name)
    {
        return mwFileMultithreadedMemTraits::allocate(size, alignment, name);
    }

    int getMountPointFromName(mwFileMountPoint*& mount_point, const char* name);
    int getMountPointFromName(mwFileMountPoint*& mount_point, const char* first,
                              const char* last) const;
    int getMountPointFromPath(mwFileMountPoint*& mount_point, const char*& remainder,
                              const char* path) const;
    int addMountPoint(mwFileMountPoint* mount_point);
    int removeMountPoint(mwFileMountPoint* mount_point);

    static mwFileMountTable* spTable;

private:
    std::vector<mwFileMountPoint*, mwFileMemAllocator<mwFileMountPoint*, 3> > mounts;
    mutable mwFileMutex mutex;
};

class mwFileDevice {
public:
    struct Callback {
        Callback() {}

        Callback& operator=(const Callback& other)
        {
            function = other.function;
            callback_data = other.callback_data;
            state = other.state;
            error = other.error;
            path = other.path;
            command = other.command;
            return *this;
        }

        mwFileErrorCallback function;
        void* callback_data;
        mwFileErrorState state;
        mwFileError error;
        const char* path;
        mwFileCommand* command;
    };

    virtual ~mwFileDevice() = 0;
    virtual void setErrorCallback(mwFileErrorCallback callback, void* callback_data) = 0;
    virtual void reportError(mwFileError error, mwFileCommand* command) = 0;
    virtual void revokeError(mwFileCommand* command) = 0;

    static void serviceCallbacks();
    static void queueErrorCallback(const Callback& callback);
    static void initializeCallbacks(u32 size);

protected:
    mwFileErrorCallback error_callback;
    void* error_callback_data;
    int error_count;

private:
    static mwProducerConsumerQueue<Callback> sQueue;
};

#endif
