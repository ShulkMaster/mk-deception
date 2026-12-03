#ifndef MW_MWFILESERVER_H
#define MW_MWFILESERVER_H

#include "mw/mwFileCommand.h"
#include "mslcpp/queue.h"

class mwFileServerManagerMultiThreaded;

template <class T, class Compare>
class reserve_priority_queue
    : public std::priority_queue<T, std::vector<T, mwFileMemAllocator<T, 3> >, Compare> {
    typedef std::priority_queue<T, std::vector<T, mwFileMemAllocator<T, 3> >, Compare> base;

public:
    reserve_priority_queue(const mwFileMemAllocator<T, 3>& a)
        : base(Compare(), std::vector<T, mwFileMemAllocator<T, 3> >(a))
    {
    }

    void reserve(size_t n) { this->c.reserve(n); }
};

class mwFileServer {
public:
    mwFileServer();
    virtual ~mwFileServer() {}
    virtual bool isInitialized() const = 0;
    virtual int service() = 0;
    virtual int addCommand(mwFileCommand* command, unsigned char priority) = 0;
    virtual bool isActive() const = 0;
    virtual bool queryActive() const = 0;

    void setManager(mwFileServerManagerMultiThreaded* value);
    void notify(bool active);
    void notifyCommandActive(mwFileCommand* command);
    void notifyCommandAdded();
    void queueCommandCallback(mwFileCommand* command);

protected:
    mwFileServerManagerMultiThreaded* manager;
    mutable mwFileMutex mutex;

    friend class mwFileServerManagerBase;
};

class mwFileServerQueued : public mwFileServer {
public:
    struct QueueItem;
    struct Queue;

    mwFileServerQueued();
    virtual ~mwFileServerQueued();
    virtual bool isInitialized() const;
    virtual int service();
    virtual int addCommand(mwFileCommand* command, unsigned char priority);
    virtual bool isActive() const;
    virtual bool queryActive() const;

    int initialize(unsigned short command_count);
    void shutdown();
    void test();

protected:
    mwFileCommand* active[3];
    Queue* pending;
    Queue* ready;
    int active_count;
    bool servicing;
};

class mwFileServerNotQueued : public mwFileServer {
public:
    mwFileServerNotQueued();
    virtual ~mwFileServerNotQueued();
    virtual bool isInitialized() const;
    virtual int service();
    virtual int addCommand(mwFileCommand* command, unsigned char priority);
    virtual bool isActive() const;
    virtual bool queryActive() const;

    int initialize(unsigned short command_count);
    void shutdown();

private:
    mwProducerConsumerQueue<mwFileCommand*> pending_commands;
    std::vector<mwFileCommand*, mwFileMemAllocator<mwFileCommand*, 3> > active_commands;
    bool initialized;
    bool servicing;
};

class mwFileServerManagerBase {
public:
    mwFileServerManagerBase();
    ~mwFileServerManagerBase();

    void shutdown();
    void addServer(mwFileServer* server);
    void removeServer(mwFileServer* server);

protected:
    std::vector<mwFileServer*, mwFileMemAllocator<mwFileServer*, 3> > servers;
    mwFileMutex mutex;
};

class mwFileServerManagerMultiThreaded : public mwFileServerManagerBase {
public:
    mwFileServerManagerMultiThreaded();
    ~mwFileServerManagerMultiThreaded();

    void initialize(u32 callback_count);
    void shutdown();
    void service();
    void serviceThread();
    bool isActive() const;
    void serviceCommands();
    void notifyServerActivityChange(bool active);
    void queueCommandCallback(mwFileCommand* command);

private:
    mwFileCondition condition;
    mwFileEvent finished;
    bool quit;
    bool running;
    mwProducerConsumerQueue<mwFileCommand*> callbacks;
};

extern mwFileServerNotQueued* mwFileGetGenericCommandServer();

#endif
