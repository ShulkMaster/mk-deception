#ifndef MW_MWFILEGCIOMIXIN_H
#define MW_MWFILEGCIOMIXIN_H

#include "dolphin/os.h"
#include "dolphin/dvd.h"
#include "dolphin/os/OSCache.h"
#include "mw/mwFileHandle.h"
#include "mw/mwFileMount.h"

class mwFileGCHandle;
class gcnDriver;
extern gcnDriver& gcnGetDriver();

class mwFileGCErrorState {
public:
    virtual void queryErrorState() = 0;
};

template <class Command>
class mwFileGCIOMixIn : public mwFileGCErrorState {
public:
    mwFileGCIOMixIn();
    virtual void queryErrorState();

    int nativeAbort();
    u32 nativeProgress() const;
    int nativeReadAsync(void* destination, u32 length,
                        unsigned long long position, unsigned char priority);
    bool nativeContinueRead(mwFileError& result);
    int nativeWriteAsync(const void* source, u32 length,
                         unsigned long long position, unsigned char priority);
    bool nativeContinueWrite(mwFileError& result);
    static void gcCallbackThunk(s32 result, DVDFileInfo* info);

    static mwFileError convertStatus(s32 status)
    {
        switch (status) {
        case DVD_STATE_END:
        case DVD_STATE_BUSY:
        case DVD_STATE_WAITING:
            return MWFILE_ERROR_NONE;
        case DVD_STATE_FATAL_ERROR:
            return MWFILE_ERROR_FATAL;
        case DVD_STATE_NO_DISK:
            return MWFILE_ERROR_NO_DISK;
        case DVD_STATE_COVER_OPEN:
            return MWFILE_ERROR_COVER_OPEN;
        case DVD_STATE_WRONG_DISK:
            return MWFILE_ERROR_WRONG_DISK;
        case DVD_STATE_CANCELED:
            return MWFILE_ERROR_ABORTED;
        case DVD_STATE_RETRY:
        default:
            return MWFILE_ERROR_DRIVE;
        }
    }

private:
    unsigned char* buffer;
    unsigned long long position;
    u32 remaining;
    u32 chunk;
    u32 progress;
    unsigned char priority;
    DVDFileInfo* file_info;
    int* open_count;
    volatile mwFileError error;
    s32 callback_result;
    bool busy;
    bool error_reported;
};

template <class Command>
mwFileGCIOMixIn<Command>::mwFileGCIOMixIn()
    : buffer(0),
      position(0),
      remaining(0),
      chunk(0),
      progress(0),
      priority(1),
      file_info(0),
      open_count(0),
      busy(false),
      error_reported(false)
{
}

template <class Command>
void mwFileGCIOMixIn<Command>::queryErrorState()
{
    DVDFileInfo* info = file_info;
    if (info != 0) {
        mwFileDevice* device;
        Command* command = static_cast<Command*>(this);
        mwFile* owner = command->getFile();
        if (owner != 0) {
            device = owner->getDevice();
        } else {
            device = 0;
        }
        if (device != 0) {
            mwFileError status = convertStatus(DVDGetCommandBlockStatus(&info->cb));
            if (error_reported &&
                (status == MWFILE_ERROR_NONE || status == MWFILE_ERROR_ABORTED ||
                 status == MWFILE_ERROR_FATAL)) {
                device->revokeError(command);
                error_reported = false;
            } else if (!error_reported && status != MWFILE_ERROR_NONE) {
                device->reportError(status, command);
                error_reported = true;
            }
        }
    }
}

template <class Command>
int mwFileGCIOMixIn<Command>::nativeAbort()
{
    return 0;
}

template <class Command>
u32 mwFileGCIOMixIn<Command>::nativeProgress() const
{
    int enabled = OSDisableInterrupts();
    u32 result = progress;
    OSRestoreInterrupts(enabled);
    return result;
}

template <class Command>
int mwFileGCIOMixIn<Command>::nativeReadAsync(void* destination, u32 length,
                                              unsigned long long offset,
                                              unsigned char read_priority)
{
    mwFileError result;

    file_info = static_cast<mwFileGCHandle*>(static_cast<Command*>(this)->getFile())
                    ->handle(read_priority, &open_count);
    if (file_info == 0) {
        return -12;
    }
    file_info->cb.user_data = this;
    buffer = static_cast<unsigned char*>(destination);
    position = offset;
    remaining = length;
    error = MWFILE_ERROR_NONE;
    callback_result = 0;
    chunk = 0;
    priority = read_priority;
    busy = false;
    nativeContinueRead(result);
    return result;
}

template <class Command>
bool mwFileGCIOMixIn<Command>::nativeContinueRead(mwFileError& result)
{
    int enabled = OSDisableInterrupts();
    bool in_progress = busy;
    OSRestoreInterrupts(enabled);
    if (in_progress) {
        result = MWFILE_ERROR_NONE;
        return true;
    }

    if (error != MWFILE_ERROR_NONE) {
        result = error;
        queryErrorState();
        file_info->cb.user_data = 0;
        file_info = 0;
        return false;
    }

    if (remaining == 0) {
        result = MWFILE_ERROR_NONE;
        if (error_reported) {
            queryErrorState();
        }
        file_info->cb.user_data = 0;
        file_info = 0;
        return false;
    }

    if (static_cast<Command*>(this)->isAborted()) {
        result = MWFILE_ERROR_ABORTED;
        queryErrorState();
        file_info->cb.user_data = 0;
        file_info = 0;
        return false;
    }

    busy = true;
    u32 length = remaining;
    if (length > 0x20000) {
        length = 0x20000;
    }
    remaining -= length;
    chunk = length;
    ++*open_count;
    DVDGetCommandBlockStatus(&file_info->cb);
    if (!DVDReadAsyncPrio(file_info, buffer, length, (s32)(position & 0x7FFFFFFF),
                          gcCallbackThunk, (priority & 3) + 1)) {
        if (error_reported) {
            queryErrorState();
        }
        file_info->cb.user_data = 0;
        file_info = 0;
        return convertStatus(DVDGetDriveStatus());
    }
    result = MWFILE_ERROR_NONE;
    return true;
}

template <class Command>
int mwFileGCIOMixIn<Command>::nativeWriteAsync(const void*, u32,
                                               unsigned long long, unsigned char)
{
    return -24;
}

template <class Command>
bool mwFileGCIOMixIn<Command>::nativeContinueWrite(mwFileError&)
{
    return false;
}

template <class Command>
void mwFileGCIOMixIn<Command>::gcCallbackThunk(s32 result, DVDFileInfo* info)
{
    mwFileGCIOMixIn* io = static_cast<mwFileGCIOMixIn*>(info->cb.user_data);

    if (result == -3) {
        io->error = MWFILE_ERROR_ABORTED;
        io->callback_result = 0;
    } else {
        s32 status = DVDGetCommandBlockStatus(&info->cb);
        if (status == 0) {
            DCInvalidateRange(io->buffer, io->chunk);
            io->callback_result = result;
            io->error = MWFILE_ERROR_NONE;
            io->progress += io->chunk;
            io->position += io->chunk;
            io->buffer += io->chunk;
        } else {
            io->callback_result = 0;
            io->error = convertStatus(status);
        }
    }

    io->busy = false;
    --*io->open_count;
    Command* command = static_cast<Command*>(io);
    gcnGetDriver().wakeupCommand(command);
}

#endif
