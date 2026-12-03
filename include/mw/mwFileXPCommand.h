#ifndef MW_MWFILEXPCOMMAND_H
#define MW_MWFILEXPCOMMAND_H

#include "mw/mwFilePlugin.h"
#include "mw/mwFileXPHandle.h"

template <class T, class H>
class mwFileXPCommand : public mwFileCommandPlugin<T> {
public:
    mwFileXPCommand(mwFileCallback completion_callback, void* completion_data,
                    mwFile* owning_file)
        : mwFileCommandPlugin<T>(completion_callback, completion_data, owning_file)
    {
    }

    virtual ~mwFileXPCommand() {}

protected:
    T* derived() { return static_cast<T*>(this); }
};

template <class H>
class mwFileXPOpenCommand : public mwFileXPCommand<mwFileXPOpenCommand<H>, H> {
public:
    mwFileXPOpenCommand(mwFileCallback completion_callback, void* completion_data,
                        const mwFileString& path, u32 flags,
                        mwFileMountPoint& mount_point);
    virtual ~mwFileXPOpenCommand();
    virtual mwFileAsyncResult getResult() const;

    int handleNotStartedState();

    int serviceState(int state)
    {
        switch (state) {
        case 0:
            return handleNotStartedState();
        }
        return mwFileCommandPlugin<mwFileXPOpenCommand<H> >::serviceState(state);
    }

private:
    mwFileString path;
};

template <class T, class H>
class mwFileXPCloseCommand : public mwFileXPCommand<T, H> {
public:
    mwFileXPCloseCommand(mwFileCallback completion_callback, void* completion_data,
                         mwFile* owning_file);
    virtual ~mwFileXPCloseCommand();
    virtual int abort();
    virtual mwFileAsyncResult getResult() const;

    int handleNotStartedState();
    int handleFlushingState();

    int serviceState(int state)
    {
        switch (state) {
        case 6:
            return handleFlushingState();
        case 0:
            return handleNotStartedState();
        }
        return mwFileCommandPlugin<T>::serviceState(state);
    }

protected:
    mwFileBuffer* buffer;
};

template <class T, class H>
class mwFileXPReadUnbufferedCommand : public mwFileXPCommand<T, H>,
                                      public mwFileCommandProgress {
public:
    mwFileXPReadUnbufferedCommand(mwFileCallback completion_callback,
                                  void* completion_data, mwFile* owning_file,
                                  unsigned long long offset, void* buffer,
                                  u32 length, unsigned char priority);
    virtual unsigned char isA(mwFileTypeInfo* type, const void*& object) const
    {
        if (type == &mwFileClassTypeInfo<mwFileCommandProgress>::sTypeInfo) {
            object = static_cast<const mwFileCommandProgress*>(this);
            return true;
        }
        object = 0;
        return false;
    }
    virtual int abort();
    virtual mwFileAsyncResult getResult() const;
    virtual int getProgressBytes(u32&);

    int handleSignalState();
    int handleReadingState();
    int handleNotStartedState();

    int serviceState(int state)
    {
        switch (state) {
        case 7:
            return handleReadingState();
        case 0:
            return handleNotStartedState();
        case 2:
            return handleSignalState();
        }
        return mwFileCommandPlugin<T>::serviceState(state);
    }

protected:
    void* buffer;
    unsigned long long offset;
    unsigned long long end_offset;
    u32 length;
    u32 bytes_read;
    unsigned char priority;
};

template <class T, class H>
class mwFileXPReadBufferedCommand : public mwFileXPCommand<T, H>,
                                    public mwFileCommandProgress {
public:
    mwFileXPReadBufferedCommand(mwFileCallback completion_callback,
                                void* completion_data, mwFile* owning_file,
                                unsigned long long offset, void* buffer,
                                u32 length, unsigned char priority);
    virtual unsigned char isA(mwFileTypeInfo* type, const void*& object) const
    {
        if (type == &mwFileClassTypeInfo<mwFileCommandProgress>::sTypeInfo) {
            object = static_cast<const mwFileCommandProgress*>(this);
            return true;
        }
        object = 0;
        return false;
    }
    virtual int abort();
    virtual int getProgressBytes(u32&);
    virtual mwFileAsyncResult getResult() const;

    int handleSignalState();
    int handleReadingState();
    int handleFillingState();
    int handleNotStartedState();

    int serviceState(int state)
    {
        T* self = this->derived();

        switch (state) {
        case 7:
            return self->handleReadingState();
        case 8:
            return self->handleFillingState();
        case 0:
            return self->handleNotStartedState();
        case 2:
            return self->handleSignalState();
        }
        return self->mwFileCommandPlugin<T>::serviceState(state);
    }

protected:
    unsigned char* current_buffer;
    unsigned char* start_buffer;
    unsigned long long current_offset;
    unsigned long long start_offset;
    u32 start_length;
    u32 current_length;
    u32 bytes_read;
    mwFileBuffer* read_buffer;
    unsigned char priority;
};

#include "mw/mwFileXPCommandImpl.h"

#endif
