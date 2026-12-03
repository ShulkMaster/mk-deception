#include "mw/mwFileServer.h"

RETAIL_LAYOUT_CHECK(mwFileCommandSizeCheck, sizeof(mwFileCommand) == 0x20);

unsigned short mwFileCommand::sRetries = 10;

void mwFileCommand::serviceCallbackAndPendingDelete()
{
    callback_depth++;
    serviceCallback();

    if (pending_delete) {
        if (callback_depth != 0) {
            callback_depth--;
        }
        deleteSelf();
    } else if (callback_depth != 0) {
        callback_depth--;
    }
}

void mwFileCommand::wakeup()
{
    _mwFilePlatformInterlockedIncrement(reference_count);
    server->notifyCommandActive(this);
}

void mwFileCommand::handleCompletion(mwFileAsyncResult result)
{
    error = result.error;
    if (callback != 0) {
        callback(this, result, callback_data);
    }
}

int mwFileCommand::getError() const
{
    return error;
}

static void fn_stub1(void)
{
    mwFileQueryable base;
}

mwFileCommand::~mwFileCommand()
{
    file = 0;
    callback_data = 0;
    server = 0;
}

mwFileCommand::mwFileCommand(
    mwFileCallback completion_callback, void* completion_data,
    mwFile* owning_file)
    : file(owning_file),
      error(0),
      callback_depth(0),
      pending_delete(0),
      reference_count(1),
      server(0),
      callback(completion_callback),
      callback_data(completion_data)
{
}
