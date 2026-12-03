#ifndef MW_MWFILEHANDLE_H
#define MW_MWFILEHANDLE_H

#include "mw/mwFilePriv.h"

class mwFileDevice;
class mwFileMountPoint;

class mwFile : public mwFileQueryable {
public:
    mwFile(mwFileMountPoint& owner, u32 open_flags);
    virtual ~mwFile() = 0;
    virtual int startCloseFileCommand(mwFileCommand*& command, mwFileCallback callback,
                                      void* callback_data) = 0;
    virtual int startReadFileCommand(mwFileCommand*& command, unsigned long long offset,
                                     void* buffer, u32 length, unsigned char priority,
                                     mwFileCallback callback, void* callback_data) = 0;
    virtual int startWriteFileCommand(mwFileCommand*& command, unsigned long long offset,
                                      const void* buffer, u32 length, unsigned char priority,
                                      mwFileCallback callback, void* callback_data) = 0;
    virtual int startFlushFileCommand(mwFileCommand*& command, mwFileCallback callback,
                                      void* callback_data) = 0;

    void updateSize(unsigned long long new_size);
    void updatePosition(unsigned long long new_position);
    int seek(long long offset, mwFileSeekOrigin origin);
    int addCommand(mwFileCommand*& command, unsigned char priority);
    mwFileDevice* getDevice() const;
    void setDebugName(const char* name);
    const char* getDebugName() const;

    const unsigned long long& getSize() const { return size; }
    unsigned long long getPosition() const { return position; }
    u32 getFlags() const { return flags; }
    void setSize(unsigned long long value) { size = value; }
    void setError(int value) { error = value; }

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
    u32 field_0x04;
    unsigned long long size;
    unsigned long long position;
    int field_0x18;
    int error;
    mwFileMountPoint* mount_point;
    u32 flags;
};

#endif
