#ifndef MW_MWFILEXPCOMMANDIMPL_H
#define MW_MWFILEXPCOMMANDIMPL_H

#include "mw/mwUtil.h"

template <class H>
mwFileXPOpenCommand<H>::mwFileXPOpenCommand(mwFileCallback completion_callback,
                                            void* completion_data, const mwFileString& path_value,
                                            u32 open_flags,
                                            mwFileMountPoint& mount_point)
    : mwFileXPCommand<mwFileXPOpenCommand<H>, H>(completion_callback, completion_data, 0),
      path(path_value)
{
    this->file = new (MW_TARGET_MEM_ALIGN_32, "mwFilePlatformHandle")
        H(mount_point, open_flags);
}

template <class H>
mwFileXPOpenCommand<H>::~mwFileXPOpenCommand()
{
    if (this->file != 0 && this->error != 0) {
        delete this->file;
        this->file = 0;
    }
}

template <class H>
mwFileAsyncResult mwFileXPOpenCommand<H>::getResult() const
{
    mwFileAsyncResult result;
    mwFileAsyncResult* r = &result;
    r->value.file = this->error != 0 ? 0 : this->file;
    r->error = this->error;
    return result;
}

template <class H>
int mwFileXPOpenCommand<H>::handleNotStartedState()
{
    if (!this->isAborted()) {
        H* handle = static_cast<H*>(this->file);
        if (handle == 0) {
            this->error = -10;
        } else {
            this->error = handle->open(path.data());
        }
    }
    return 2;
}

template <class T, class H>
mwFileXPCloseCommand<T, H>::mwFileXPCloseCommand(mwFileCallback completion_callback,
                                                 void* completion_data, mwFile* owning_file)
    : mwFileXPCommand<T, H>(completion_callback, completion_data, owning_file), buffer(0)
{
}

template <class T, class H>
mwFileXPCloseCommand<T, H>::~mwFileXPCloseCommand()
{
    if (this->error == 0) {
        delete this->file;
        this->file = 0;
    }
}

template <class T, class H>
int mwFileXPCloseCommand<T, H>::abort()
{
    int result = mwFileCommandPluginBase::abort();
    if (result == 0 && this->signal_state == 6) {
        result = this->derived()->nativeAbort();
    }
    return result;
}

template <class T, class H>
mwFileAsyncResult mwFileXPCloseCommand<T, H>::getResult() const
{
    mwFileAsyncResult result;
    result.value.bytes = this->error;
    result.error = this->error;
    return result;
}

template <class T, class H>
int mwFileXPCloseCommand<T, H>::handleNotStartedState()
{
    if (this->isAborted()) {
        this->error = -16;
        this->file = 0;
    } else {
        if ((static_cast<H*>(this->file)->getFlags() & 2) != 0) {
            if (!static_cast<H*>(this->file)->lockBuffer(buffer)) {
                this->error = -12;
                return 2;
            }
            if (buffer->getLength() != 0 && buffer->isDirty()) {
                u32 padded =
                    buffer->padToAlignment(static_cast<H*>(this->file)->getReadAlign());
                this->error = this->derived()->nativeWriteAsync(buffer->getData(), padded,
                                                                       buffer->getPosition(), 1);
                if (this->error != 0) {
                    return 2;
                }
                return 6;
            }
            static_cast<H*>(this->file)->unlockBuffer();
        }
        this->error = static_cast<H*>(this->file)->close();
    }
    return 2;
}

template <class T, class H>
int mwFileXPCloseCommand<T, H>::handleFlushingState()
{
    mwFileError result;

    if (this->derived()->nativeContinueWrite(result)) {
        return 6;
    }
    if (result != 0) {
        this->error = result;
        static_cast<H*>(this->file)->unlockBuffer();
        return 2;
    }
    buffer->reset(~0ULL, 0);
    static_cast<H*>(this->file)->unlockBuffer();
    buffer = 0;
    if (this->error == 0) {
        this->error = static_cast<H*>(this->file)->close();
    }
    return 2;
}

template <class T, class H>
mwFileXPReadUnbufferedCommand<T, H>::mwFileXPReadUnbufferedCommand(
    mwFileCallback completion_callback, void* completion_data, mwFile* owning_file,
    unsigned long long offset_value, void* destination, u32 read_length,
    unsigned char read_priority)
    : mwFileXPCommand<T, H>(completion_callback, completion_data, owning_file),
      buffer(destination),
      offset(offset_value),
      end_offset(offset_value + read_length),
      length(read_length),
      bytes_read(0),
      priority(read_priority)
{
}

template <class T, class H>
int mwFileXPReadUnbufferedCommand<T, H>::abort()
{
    int result = mwFileCommandPluginBase::abort();
    if (result == 0 && this->signal_state == 7) {
        result = this->derived()->nativeAbort();
    }
    return result;
}

template <class T, class H>
mwFileAsyncResult mwFileXPReadUnbufferedCommand<T, H>::getResult() const
{
    mwFileAsyncResult result;
    result.error = this->error;
    result.value.bytes = bytes_read;
    return result;
}

template <class T, class H>
int mwFileXPReadUnbufferedCommand<T, H>::getProgressBytes(u32& bytes)
{
    if (this->signal_state != 0) {
        bytes = this->derived()->nativeProgress();
    } else {
        bytes = 0;
    }
    return 0;
}

template <class T, class H>
int mwFileXPReadUnbufferedCommand<T, H>::handleSignalState()
{
    return mwFileCommandPluginBase::handleSignalState();
}

template <class T, class H>
int mwFileXPReadUnbufferedCommand<T, H>::handleReadingState()
{
    mwFileError result;
    mwFileGCIOMixIn<T>& io = *this->derived();

    if (!io.nativeContinueRead(result)) {
        if (this->isAborted()) {
            bytes_read = 0;
            this->error = -16;
            return 2;
        }
        if (result != 0) {
            this->error = result;
            bytes_read = 0;
            return 2;
        }
        bytes_read = io.nativeProgress();
        return 2;
    }
    _mwFilePlatformInterlockedDecrement(this->reference_count);
    return 7;
}

template <class T, class H>
int mwFileXPReadUnbufferedCommand<T, H>::handleNotStartedState()
{
    bytes_read = 0;
    if (this->isAborted()) {
        this->error = -16;
        return 2;
    }
    this->error = this->derived()->nativeReadAsync(buffer, length, offset, priority);
    if (this->error != 0) {
        return 2;
    }
    return 7;
}

template <class T, class H>
mwFileXPReadBufferedCommand<T, H>::mwFileXPReadBufferedCommand(
    mwFileCallback completion_callback, void* completion_data, mwFile* owning_file,
    unsigned long long offset_value, void* destination, u32 read_length,
    unsigned char read_priority)
    : mwFileXPCommand<T, H>(completion_callback, completion_data, owning_file),
      current_buffer(static_cast<unsigned char*>(destination)),
      start_buffer(current_buffer),
      current_offset(offset_value),
      start_offset(offset_value),
      start_length(read_length),
      current_length(read_length),
      bytes_read(0),
      read_buffer(0),
      priority(read_priority)
{
}

template <class T, class H>
int mwFileXPReadBufferedCommand<T, H>::abort()
{
    int result = mwFileCommandPluginBase::abort();
    if (result == 0 && this->signal_state == 3) {
        result = this->derived()->nativeAbort();
    }
    return result;
}

template <class T, class H>
mwFileAsyncResult mwFileXPReadBufferedCommand<T, H>::getResult() const
{
    mwFileAsyncResult result;
    result.error = this->error;
    result.value.bytes = bytes_read;
    return result;
}

template <class T, class H>
int mwFileXPReadBufferedCommand<T, H>::getProgressBytes(u32& bytes)
{
    if (this->signal_state != 0) {
        bytes = bytes_read;
    } else {
        bytes = 0;
    }
    return 0;
}

template <class T, class H>
int mwFileXPReadBufferedCommand<T, H>::handleSignalState()
{
    if (read_buffer != 0) {
        if (this->error != 0) {
            read_buffer->reset(~0ULL, 0);
        }
        static_cast<H*>(this->file)->unlockBuffer();
        read_buffer = 0;
    }
    return mwFileCommandPluginBase::handleSignalState();
}

template <class T, class H>
int mwFileXPReadBufferedCommand<T, H>::handleReadingState()
{
    u32 fill_length;
    unsigned long long aligned_offset;

    if (this->isAborted()) {
        bytes_read = 0;
        this->error = -16;
        return 2;
    }

    if (!(current_offset < this->getFile()->getSize())) {
        this->error = -9;
        return 2;
    }

    bytes_read += read_buffer->readInRange(current_buffer, current_length, current_offset);
    if (current_length == 0) {
        this->error = 0;
        return 2;
    }

    if ((current_offset & (static_cast<H*>(this->getFile())->getFileAlign() - 1)) != 0) {
        aligned_offset =
            mwRoundUp(current_offset, static_cast<H*>(this->getFile())->getFileAlign()) -
            static_cast<H*>(this->getFile())->getFileAlign();
    } else {
        aligned_offset = current_offset;
    }

    fill_length = read_buffer->getCapacity();
    if (aligned_offset + fill_length > this->getFile()->getSize()) {
        fill_length = this->getFile()->getSize() - aligned_offset;
    }
    read_buffer->reset(aligned_offset, fill_length);

    this->error = this->derived()->nativeReadAsync(
        read_buffer->getData(),
        mwRoundUp(fill_length, static_cast<H*>(this->getFile())->getReadAlign()), aligned_offset,
        priority);
    if (this->error != 0) {
        return 2;
    }
    return 8;
}

template <class T, class H>
int mwFileXPReadBufferedCommand<T, H>::handleFillingState()
{
    mwFileError result;

    if (!this->derived()->nativeContinueRead(result)) {
        if (this->isAborted()) {
            bytes_read = 0;
            this->error = -16;
            return 2;
        }
        if (result != 0) {
            this->error = result;
            bytes_read = 0;
            return 2;
        }
        return 7;
    }
    _mwFilePlatformInterlockedDecrement(this->reference_count);
    return 8;
}

template <class T, class H>
int mwFileXPReadBufferedCommand<T, H>::handleNotStartedState()
{
    bytes_read = 0;
    current_offset = start_offset;
    current_length = start_length;
    current_buffer = start_buffer;
    if (this->isAborted()) {
        this->error = -16;
        return 2;
    }
    return static_cast<H*>(this->file)->lockBuffer(read_buffer) ? 7 : 0;
}

#endif
