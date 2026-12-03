#include "mw/mwFileHandle.h"
#include "mw/mwFileMount.h"
#include "mw/mwFileServer.h"

RETAIL_LAYOUT_CHECK(mwFileSizeCheck, sizeof(mwFile) == 0x28);

void mwFile::updateSize(unsigned long long new_size)
{
    size = new_size;
}

int mwFile::seek(long long offset, mwFileSeekOrigin origin)
{
    int result = 0;

    switch (origin) {
    case MWF_SEEK_START:
        if (offset >= 0) {
            position = offset;
        } else {
            _mwFileNoOp(
                "mwFile: ERROR - seek tried to go beyond beginning of %s in seek mode MWF_SEEK_START\n",
                "");
            result = -9;
            position = 0;
        }
        break;

    case MWF_SEEK_CURRENT:
        if (offset >= 0) {
            position += offset;
        } else {
            offset = -(unsigned long long)offset;
            if (position < (unsigned long long)offset) {
                _mwFileNoOp(
                    "mwFile: ERROR - seek of %d bytes tried to go beyond beginning of %s in seek mode MWF_SEEK_CURRENT\n", (int)offset,
                    "");
                result = -9;
                position = 0;
            } else {
                position -= offset;
            }
        }
        break;

    case MWF_SEEK_END:
        if (offset < 0) {
            _mwFileNoOp(
                "mwFile: ERROR - seek of %d bytes exceeded end of %s in seek mode MWF_SEEK_END\n", (int)offset,
                "");
            result = -9;
            position = size;
        } else if (size < (unsigned long long)offset) {
            _mwFileNoOp(
                "mwFile: ERROR - seek of %d bytes tried to go beyond beginning of %s\n", (int)offset,
                "");
            result = -9;
            position = 0;
        } else {
            position = size - offset;
        }
        break;
    }

    if (position > size) {
        _mwFileNoOp(
            "mwFile: WARNING - seek of %d bytes past end of %s, which has size of %d bytes\n", (int)offset,
            "", (int)size);
        result = -9;
        position = size;
    }

    error = result;
    return result;
}

int mwFile::addCommand(mwFileCommand*& command, unsigned char priority)
{
    mwFileCommand* queued_command = command;
    int result;

    if (queued_command == 0) {
        return -10;
    }

    result = mount_point->getServer().addCommand(queued_command, priority);
    if (result != 0) {
        delete command;
        command = 0;
        return result;
    }
    return 0;
}

mwFileDevice* mwFile::getDevice() const
{
    void* queried_object;
    mwFileDevice* device;

    if (mount_point->isA(
            &mwFileClassTypeInfo<mwFileDevice>::sTypeInfo, queried_object)) {
        device = static_cast<mwFileDevice*>(queried_object);
    } else {
        device = 0;
    }

    if (device != 0) {
        return device;
    }
    return 0;
}

void mwFile::setDebugName(const char*)
{
}

const char* mwFile::getDebugName() const
{
    return "";
}

mwFile::~mwFile()
{
    _mwFilePlatformInterlockedDecrement(mount_point->referenceCount());
}

mwFile::mwFile(mwFileMountPoint& owner, u32 open_flags)
    : size(0),
      position(0),
      field_0x18(0),
      error(0),
      mount_point(&owner),
      flags(open_flags)
{
    _mwFilePlatformInterlockedIncrement(owner.referenceCount());
}
