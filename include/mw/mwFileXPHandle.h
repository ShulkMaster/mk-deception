#ifndef MW_MWFILEXPHANDLE_H
#define MW_MWFILEXPHANDLE_H

#include "mw/mwFilePlugin.h"
#include "runtime/cstring.h"

class mwFileBuffer {
public:
    mwFileBuffer();
    ~mwFileBuffer();

    u32 readInRange(unsigned char*& destination, u32& length, unsigned long long& position);
    u32 writeInRange(const unsigned char*& source, u32& length, unsigned long long& position);
    void reset(unsigned long long position, u32 length);
    void shutdown();
    int initialize(u32 size, mwTargetMemAlign alignment);

    unsigned long long getPosition() const { return file_position; }
    unsigned char* getData() const { return buffer; }
    u32 getLength() const { return buffer_end - buffer; }
    u32 getCapacity() const { return capacity; }
    bool isDirty() const { return dirty; }

    u32 padToAlignment(u32 alignment)
    {
        u32 mask = alignment - 1;
        u32 length = getLength();
        u32 padded = (length + mask) & ~mask;
        if (padded != length) {
            memset(buffer + length, 0, padded - length);
        }
        return padded;
    }

private:
    unsigned long long file_position;
    u32 capacity;
    unsigned char* buffer;
    unsigned char* buffer_end;
    bool dirty;
};

template <class T, class H>
class mwFileXPCommand : public mwFileCommandPlugin<T> {
public:
    mwFileXPCommand(mwFileCallback completion_callback, void* completion_data,
                    mwFile* owning_file)
        : mwFileCommandPlugin<T>(completion_callback, completion_data, owning_file)
    {
    }

    virtual ~mwFileXPCommand();
};

template <class T, class H>
mwFileXPCommand<T, H>::~mwFileXPCommand()
{
}

template <class H>
class mwFileXPHandle : public mwFile {
public:
    mwFileXPHandle(mwFileMountPoint& mount_point, u32 open_flags);
    virtual ~mwFileXPHandle();
    virtual u32 getReadAlign() = 0;
    virtual u32 getFileAlign() = 0;

    static void setBufferSize(u32 size);
    static u32 getBufferSize();
    bool lockBuffer(mwFileBuffer*& locked_buffer);
    void unlockBuffer();
    int close();
    int open(const char* path);

protected:
    mwFileBuffer buffer;
    bool buffer_locked;

private:
    static u32 sBufferSize;
};

template <class H>
u32 mwFileXPHandle<H>::sBufferSize = 0x8000;

template <class H>
mwFileXPHandle<H>::mwFileXPHandle(mwFileMountPoint& mount_point, u32 open_flags)
    : mwFile(mount_point, open_flags), buffer_locked(false)
{
    buffer.initialize(getBufferSize(), MW_TARGET_MEM_ALIGN_BUFFER);
}

template <class H>
mwFileXPHandle<H>::~mwFileXPHandle()
{
    buffer.shutdown();
}

template <class H>
void mwFileXPHandle<H>::setBufferSize(u32 size)
{
    sBufferSize = size;
}

template <class H>
u32 mwFileXPHandle<H>::getBufferSize()
{
    return sBufferSize;
}

template <class H>
bool mwFileXPHandle<H>::lockBuffer(mwFileBuffer*& locked_buffer)
{
    if (buffer_locked) {
        return false;
    }
    buffer_locked = true;
    locked_buffer = &buffer;
    return true;
}

template <class H>
void mwFileXPHandle<H>::unlockBuffer()
{
    buffer_locked = false;
}

template <class H>
int mwFileXPHandle<H>::close()
{
    return static_cast<H*>(this)->nativeClose();
}

template <class H>
int mwFileXPHandle<H>::open(const char* path)
{
    if (buffer.getData() == 0) {
        return -10;
    }
    int error = static_cast<H*>(this)->nativeOpen(path, flags);
    if (error != 0) {
        return error;
    }
    setDebugName(path);
    if ((flags & 4) != 0) {
        position = size;
    } else {
        position = 0;
    }
    return 0;
}

#endif
