#include "mw/mwFileHandle.h"
#include "mw/mwFileMount.h"
#include "mw/mwFileServer.h"

template class mwFileClassTypeInfo<mwFileCommandProgress>;

RETAIL_LAYOUT_CHECK(mwFileCommandSizeCheck, sizeof(mwFileCommand) == 0x20);
RETAIL_LAYOUT_CHECK(mwFileFailCommandSizeCheck,
    sizeof(mwFileFailCommand<0, -9>) == 0x24);

static const u32 MWF_OPEN_READ = 1;

static int fn_stub1(void)
{
    _mwFileNoOp("mwFile: ERROR - calling mwFileGetCommandProgress on a command that can "
                "not report progress\n");
    _mwFileNoOp("mwFile: ERROR - failure to read command progress\n");
    return -1;
}

void mwFileFreeCommand(mwFileCommand* command)
{
    if (command != 0) {
        command->deleteSelf();
    }
}

mwFileAsyncResult mwFileWaitForCompletion(
    mwFileCommand* command)
{
    mwFileAsyncResult result;
    result = command->waitForCompletion();
    return result;
}

unsigned char mwFileIsCommandCompleted(
    mwFileCommand* command, mwFileAsyncResult* result)
{
    if (command->isCompleted(*result)) {
        mwFileTick();
        return 1;
    }
    return 0;
}

int mwFileAbortCommand(mwFileCommand* command)
{
    int result = command->abort();
    if (result != 0) {
        _mwFileNoOp("mwFile: ERROR - failure aborting command\n");
        return result;
    }
    return 0;
}

mwFileCommand* mwFileWriteAsync(
    mwFile* file, long long offset, void* buffer, u32 length,
    unsigned char priority, mwFileCallback completion_callback, void* completion_data)
{
    mwFileCommand* command;
    int result;

    if (length == 0) {
        command = new (MW_TARGET_MEM_ALIGN_32, "zero byte read/write command")
            mwFileFailCommand<0, 0>(
                completion_callback, completion_data, file);
        if (command == 0) {
            result = -10;
        } else {
            result = mwFileGetGenericCommandServer()->addCommand(
                command, priority & 3);
        }
    } else {
        result = file->startWriteFileCommand(
            command, offset, buffer, length, priority,
            completion_callback, completion_data);
    }

    if (result != 0) {
        _mwFileNoOp("mwFile: ERROR - failure starting async write: %d\n", result);
        return 0;
    }
    return command;
}

mwFileCommand* mwFileReadAsync(
    mwFile* file, unsigned long long offset, void* buffer, u32 length,
    unsigned char priority, mwFileCallback completion_callback, void* completion_data)
{
    mwFileCommand* command;
    int result;
    unsigned long long file_size;

    if (file == 0) {
        _mwFileNoOp("mwFile: ERROR - passed a NULL file handle in mwFileReadAsync\n");
        return 0;
    }
    if (buffer == 0) {
        _mwFileNoOp("mwFile: ERROR - passed a NULL buffer in mwFileReadAsync\n");
        return 0;
    }

    file_size = file->getSize();
    if (file_size < offset) {
        _mwFileNoOp(
            "mwFile: ERROR - file read out of range (%s, offset - %d, file size - %d)\n", file->getDebugName(),
            (int)offset, file_size);
        command = new (MW_TARGET_MEM_ALIGN_32,
                       "out of range read command")
            mwFileFailCommand<0, -9>(
                completion_callback, completion_data, file);
        if (command == 0) {
            result = -10;
        } else {
            result = mwFileGetGenericCommandServer()->addCommand(
                command, priority & 3);
        }
    } else {
        if (file_size < offset + length) {
            u32 truncated_length =
                file_size - offset;
            _mwFileNoOp(
                "mwFile: INFO - truncating read beyond end of file (%s, offset - %d): was %d bytes, now %d bytes\n", file->getDebugName(),
                (int)offset, length, truncated_length);
            length = truncated_length;
        }

        if (length == 0) {
            command = new (
                MW_TARGET_MEM_ALIGN_32, "zero byte read/write command")
                mwFileFailCommand<0, 0>(
                    completion_callback, completion_data, file);
            if (command == 0) {
                result = -10;
            } else {
                result = mwFileGetGenericCommandServer()->addCommand(
                    command, priority & 3);
            }
        } else {
            result = file->startReadFileCommand(
                command, offset, buffer, length, priority,
                completion_callback, completion_data);
        }
    }

    if (result != 0) {
        _mwFileNoOp("mwFile: ERROR - failure starting async read: %d\n", result);
        return 0;
    }
    return command;
}

extern "C" mwFileCommand* mwFileFlushAsync(
    mwFile* file, mwFileCallback completion_callback, void* completion_data)
{
    mwFileCommand* command;
    int result = file->startFlushFileCommand(
        command, completion_callback, completion_data);

    if (result != 0) {
        _mwFileNoOp("mwFile: ERROR - failure starting async flush: %d\n", result);
        return 0;
    }
    return command;
}

mwFileCommand* mwFileCloseAsync(
    mwFile* file, mwFileCallback completion_callback, void* completion_data)
{
    mwFileCommand* command;
    int result = file->startCloseFileCommand(
        command, completion_callback, completion_data);

    if (result != 0) {
        _mwFileNoOp("mwFile: ERROR - failure starting async close: %d\n", result);
        return 0;
    }
    return command;
}

mwFileCommand* mwFileOpenAsync(
    const char* path, int flags, mwFileCallback completion_callback,
    void* completion_data)
{
    mwFileCommand* command;
    mwFileMountPoint* mount_point;
    const char* relative_path;

    u32 read_mode = flags & 1;
    if (read_mode != 0 && (flags & 2) != 0) {
        _mwFileNoOp("mwFile - WARNING - opening files for reading AND writing not supported, buffers may not be consistent - %s\n", path);
    }
    if (read_mode == 0 && (flags & 2) == 0) {
        _mwFileNoOp("mwFile - WARNING - neither MWF_OPEN_READ nor MWF_OPEN_WRITE provided to mwFileOpenAsync - defaulting to MWF_OPEN_READ on file %s\n", path);
        flags |= MWF_OPEN_READ;
    }

    _mwFileNoOp(
        "mwFile: INFO - mwFileOpenAsync(%s, 0x%x, %p, %p)\n", path, flags,
        completion_callback, completion_data);

    int result = mwFileMountTable::get().getMountPointFromPath(
        mount_point, relative_path, path);
    if (result != 0) {
        _mwFileNoOp("mwFile: ERROR - couldn't find mount point for async open of %s\n", path);
        return 0;
    }

    result = mount_point->startOpenFileCommand(
        command, relative_path, flags,
        completion_callback, completion_data);
    if (result != 0) {
        _mwFileNoOp("mwFile: ERROR - failure starting async open: %d\n", result);
        return 0;
    }
    return command;
}
