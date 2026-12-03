#include "mw/mwFilePlugin.h"

RETAIL_LAYOUT_CHECK(mwFileCommandSizeCheck, sizeof(mwFileCommand) == 0x20);
RETAIL_LAYOUT_CHECK(mwFileCommandPluginBaseSizeCheck,
    sizeof(mwFileCommandPluginBase) == 0x28);

void mwFileCommandPluginBase::deleteSelf()
{
    if (signal_state != 1 || callback_depth != 0) {
        pending_delete = 1;
    } else {
        close();
        delete this;
    }
}

void mwFileCommandPluginBase::serviceCallback()
{
    signal_state = 1;
    handleCompletion(getResult());
}

int mwFileCommandPluginBase::handleSignalState()
{
    return 4;
}

int mwFileCommandPluginBase::abort()
{
    if (signal_state != 2 && signal_state != 1) {
        aborted = 1;
    }
    return 0;
}

unsigned char mwFileCommandPluginBase::isAborted() const
{
    return aborted;
}

unsigned char mwFileCommandPluginBase::isCompleted(
    mwFileAsyncResult& result) const
{
    if (signal_state == 1) {
        result = getResult();
        return 1;
    }
    return 0;
}

mwFileAsyncResult mwFileCommandPluginBase::waitForCompletion() const
{
    while (signal_state != 1) {
        _mwFileTickEx(true);
    }
    return getResult();
}

int mwFileCommandPluginBase::close()
{
    return 0;
}

mwFileCommandPluginBase::mwFileCommandPluginBase(
    mwFileCallback completion_callback, void* completion_data,
    mwFile* owning_file)
    : mwFileCommand(completion_callback, completion_data, owning_file),
      aborted(0),
      signal_state(0)
{
}
