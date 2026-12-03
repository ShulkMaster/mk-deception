#include "mw/mwFileServer.h"
#include "mw/mwFileMount.h"

#include "runtime/cstring.h"

struct mwFileServerEraseRange {
    mwFileServer** first;
    mwFileServer** last;
};

struct mwFileServerQueued::QueueItem {
    QueueItem() {}
    QueueItem(mwFileCommand* c, unsigned char p) : command(c), priority(p), sequence(0) {}

    bool operator<(const QueueItem& x) const
    {
        if ((priority & 3u) < (x.priority & 3u)) {
            return true;
        }
        if ((priority & 3u) == (x.priority & 3u)) {
            return sequence < x.sequence;
        }
        return false;
    }
    bool operator>(const QueueItem& x) const { return x < *this; }

    mwFileCommand* command;
    unsigned char priority;
    s32 sequence;
};

struct mwFileServerQueued::Queue {
    Queue() : sequence(0), queue(mwFileMemAllocator<QueueItem, 3>()) {}

    static void* operator new(size_t size, mwTargetMemAlign alignment,
                              const char* name)
    {
        return mwFileMultithreadedMemTraits::allocate(size, alignment, name);
    }

    static void operator delete(void* object)
    {
        if (object != 0) {
            mwFileMultithreadedMemTraits::deallocate(object);
        }
    }

    void reserve(size_t n) { queue.reserve(n); }
    bool empty() const { return queue.empty(); }
    const QueueItem& top() const { return queue.top(); }
    void pop() { queue.pop(); }

    void push(QueueItem item)
    {
        item.sequence = sequence++;
        queue.push(item);
    }

    s32 sequence;
    reserve_priority_queue<QueueItem, std::greater<QueueItem> > queue;
};

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x48); rebuilt from the class layout (manager cleared, mutex built), compiles to 0x48. */
mwFileServer::mwFileServer() : manager(0)
{
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x08); body inferred from the name (stores manager), compiles to 0x08. */
void mwFileServer::setManager(mwFileServerManagerMultiThreaded* value)
{
    manager = value;
}

void mwFileServer::queueCommandCallback(mwFileCommand* command)
{
    manager->queueCommandCallback(command);
}

void mwFileServer::notifyCommandAdded()
{
    notify(queryActive());
}

void mwFileServer::notifyCommandActive(mwFileCommand*)
{
    notify(queryActive());
}

void mwFileServer::notify(bool active)
{
    if (active) {
        manager->notifyServerActivityChange(active);
    }
}

mwFileServerManagerBase::mwFileServerManagerBase()
{
    servers.reserve(10);
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x5c); empty body, member destructors only, compiles to 0x5c. */
mwFileServerManagerBase::~mwFileServerManagerBase()
{
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x50); rebuilt as clear plus swap with an empty vector, no donor, compiles to 0x50. */
void mwFileServerManagerBase::shutdown()
{
    std::vector<mwFileServer*, mwFileMemAllocator<mwFileServer*, 3> > empty;
    servers.clear();
    servers.swap(empty);
}

void mwFileServerManagerBase::addServer(mwFileServer* server)
{
    mwFileMutexLock lock(mutex);
    if (std::find(servers.begin(), servers.end(), server) == servers.end()) {
        server->manager = static_cast<mwFileServerManagerMultiThreaded*>(this);
        servers.push_back(server);
    }
}

void mwFileServerManagerBase::removeServer(mwFileServer* server)
{
    mwFileMutexLock lock(mutex);
    server->manager = 0;
    mwFileServerEraseRange range;
    range.last = servers.end();
    range.first = std::remove(servers.begin(), servers.end(), server);
    servers.erase(range.first, range.last);
}

mwFileServerManagerMultiThreaded::mwFileServerManagerMultiThreaded()
    : quit(false), running(false)
{
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x74); empty body, member and base destructors only, compiles to 0x74. */
mwFileServerManagerMultiThreaded::~mwFileServerManagerMultiThreaded()
{
}

void mwFileServerManagerMultiThreaded::initialize(u32 callback_count)
{
    quit = false;
    finished.reset();
    callbacks.resize(callback_count);
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x70); rebuilt from the quit/condition/finished protocol of serviceThread, no donor, compiles to 0x48 (0x28 short, missing step unknown). */
void mwFileServerManagerMultiThreaded::shutdown()
{
    quit = true;
    condition.signal();
    finished.wait();
    mwFileServerManagerBase::shutdown();
}

void mwFileServerManagerMultiThreaded::service()
{
    if (!_mwFilePlatformIsInServiceThread()) {
        mwFileDevice::serviceCallbacks();
        mwFileCommand* command;
        while (callbacks.consumeNonBlocking(command)) {
            command->serviceCallbackAndPendingDelete();
        }
    }
}

void mwFileServerManagerMultiThreaded::serviceThread()
{
    running = true;
    while (!quit) {
        mutex.lock();
        while (!isActive()) {
            condition.wait(mutex);
        }
        mutex.unlock();
        serviceCommands();
        notifyServerActivityChange(false);
        _mwFilePlatformYieldTimeSlice();
    }
    running = false;
    finished.set();
}

bool mwFileServerManagerMultiThreaded::isActive() const
{
    for (mwFileServer* const* it = servers.begin(); it != servers.end(); ++it) {
        if ((*it)->isActive()) {
            return true;
        }
    }
    return false;
}

void mwFileServerManagerMultiThreaded::serviceCommands()
{
    static mwFileServer* sHackServerArray[10];
    mwFileServer** last;

    {
        mwFileMutexLock lock(mutex);
        mwFileServer** source_end = servers.end();
        mwFileServer** source_begin = servers.begin();
        last = std::copy(source_begin, source_end, sHackServerArray);
    }
    for (mwFileServer** it = sHackServerArray; it != last; ++it) {
        if ((*it)->queryActive()) {
            (*it)->service();
        }
    }
}

void mwFileServerManagerMultiThreaded::notifyServerActivityChange(bool active)
{
    mwFileMutexLock lock(mutex);
    if (active) {
        condition.signal();
    } else {
        mwFileServer** it = servers.begin();
        mwFileServer** last = servers.end();
        for (; it != last; ++it) {
            if ((*it)->queryActive()) {
                break;
            }
        }
        if (it != servers.end()) {
            condition.signal();
        }
    }
}

void mwFileServerManagerMultiThreaded::queueCommandCallback(mwFileCommand* command)
{
    callbacks.produce(command);
}

mwFileServerNotQueued::mwFileServerNotQueued() : initialized(false), servicing(false)
{
}

mwFileServerNotQueued::~mwFileServerNotQueued()
{
}

int mwFileServerNotQueued::initialize(unsigned short command_count)
{
    pending_commands.resize(command_count);
    active_commands.reserve(command_count);
    initialized = true;
    return 0;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x58); rebuilt as clear plus swap with an empty vector, no donor, compiles to 0x50 (0x8 short). */
void mwFileServerNotQueued::shutdown()
{
    std::vector<mwFileCommand*, mwFileMemAllocator<mwFileCommand*, 3> > empty;
    active_commands.clear();
    active_commands.swap(empty);
}

bool mwFileServerNotQueued::isInitialized() const
{
    return initialized;
}

int mwFileServerNotQueued::service()
{
    mwFileMutexLock lock(mutex);
    if (!servicing) {
        servicing = true;
    } else {
        return 0;
    }

    mwFileCommand* command;
    while (pending_commands.consumeNonBlocking(command)) {
        active_commands.push_back(command);
    }

    mwFileCommand** it = active_commands.begin();
    mwFileCommand** last = active_commands.end();
    while (it != last) {
        switch ((*it)->service()) {
        case 2: {
            mwFileCommand* finished = *it;
            it = active_commands.erase(it);
            last = active_commands.end();
            queueCommandCallback(finished);
            break;
        }
        case 0:
        case 1:
            ++it;
            break;
        }
    }
    {
        mwFileMutexLock flush(mutex);
    }
    servicing = false;
    return 0;
}

int mwFileServerNotQueued::addCommand(mwFileCommand* command, unsigned char)
{
    {
        mwFileMutexLock lock(mutex);
        command->server = this;
        pending_commands.produce(command);
    }
    notifyCommandAdded();
    return 0;
}

bool mwFileServerNotQueued::isActive() const
{
    return queryActive();
}

bool mwFileServerNotQueued::queryActive() const
{
    bool active;
    {
        mwFileMutexLock lock(mutex);
        mwFileCommand* const* it = active_commands.begin();
        mwFileCommand* const* last = active_commands.end();
        for (; it != last; ++it) {
            if ((*it)->reference_count > 0) {
                break;
            }
        }
        active = it != last;
    }
    bool result = active;
    if (!result) {
        bool empty;
        {
            mwFileMutexLock lock(pending_commands.mutex);
            empty = pending_commands.buffer.empty();
        }
        result = empty == false;
    }
    return result;
}

mwFileServerQueued::mwFileServerQueued() : pending(0), active_count(0), servicing(false)
{
    memset(active, 0, sizeof(active));
}

mwFileServerQueued::~mwFileServerQueued()
{
    delete pending;
    pending = 0;
    delete ready;
    ready = 0;
}

int mwFileServerQueued::initialize(unsigned short command_count)
{
    if (pending != 0) {
        return 0;
    }
    pending = new (MW_TARGET_MEM_ALIGN_32, "mwFile priority queue") Queue;
    if (pending == 0) {
        _mwFileNoOp("mwFile: ERROR - could not allocate priority queue\n");
        return -10;
    }
    pending->reserve(command_count);
    ready = new (MW_TARGET_MEM_ALIGN_32, "mwFile internal priority queue") Queue;
    if (ready == 0) {
        _mwFileNoOp("mwFile: ERROR - could not allocate internal priority queue\n");
        return -10;
    }
    ready->reserve(command_count);
    return 0;
}

void mwFileServerQueued::shutdown()
{
    delete pending;
    pending = 0;
    delete ready;
    ready = 0;
}

bool mwFileServerQueued::isInitialized() const
{
    return pending != 0 && ready != 0;
}

int mwFileServerQueued::addCommand(mwFileCommand* command, unsigned char priority)
{
    {
        mwFileMutexLock lock(mutex);
        if (pending == 0) {
            return -4;
        }
        pending->push(QueueItem(command, priority));
        command->server = this;
    }
    notifyCommandAdded();
    return 0;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x2a0); rebuilt around the pooled "TestCommand" FailCommand<0,0> and a local server, compiles to 0x114 (rest unknown). */
void mwFileServerQueued::test()
{
    mwFileCommand* command = new (MW_TARGET_MEM_ALIGN_32, "TestCommand") mwFileFailCommand<0, 0>(0, 0, 0);
    mwFileServerQueued server;
    mwFileFailCommand<0, 0> local(0, 0, 0);
    server.initialize(10);
    server.addCommand(command, 0);
}

int mwFileServerQueued::service()
{
    bool more = true;

    if (servicing) {
        return 0;
    }
    servicing = true;
    while (more) {
        {
            mwFileMutexLock lock(mutex);
            while (!pending->empty()) {
                ready->push(pending->top());
                pending->pop();
            }
        }
        if (ready->empty()) {
            if (active_count == 0) {
                servicing = false;
                return 0;
            }
        } else if (active_count < 3) {
            unsigned char priority = ready->top().priority;
            mwFileMutexLock lock(mutex);
            if (active[priority & 3] == 0) {
                active[priority & 3] = ready->top().command;
                active_count++;
                ready->pop();
            }
        }

        mwFileCommand* command = 0;
        unsigned char i;
        for (i = 0; i <= 2; i++) {
            if (active[i] != 0) {
                if (active[i]->reference_count > 0) {
                    command = active[i];
                }
                break;
            }
        }
        if (command == 0) {
            servicing = false;
            return 0;
        }
        switch (command->service()) {
        case 0:
            break;
        case 2: {
            {
                mwFileMutexLock lock(mutex);
                active[i] = 0;
            }
            queueCommandCallback(command);
            active_count--;
            break;
        }
        case 1:
            more = false;
            break;
        }
    }
    servicing = false;
    return 0;
}

bool mwFileServerQueued::isActive() const
{
    return queryActive();
}

bool mwFileServerQueued::queryActive() const
{
    mwFileMutexLock lock(mutex);
    if (!pending->empty()) {
        return true;
    }
    for (unsigned char i = 0; i <= 2; i++) {
        if (active[i] != 0) {
            return active[i]->reference_count > 0;
        }
    }
    return false;
}
