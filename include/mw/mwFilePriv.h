#ifndef MW_MWFILEPRIV_H
#define MW_MWFILEPRIV_H

#include "dolphin/os.h"
#include "mw/mwFile.h"
#include "mslcpp/memory.h"
#include "mslcpp/vector.h"

class mwFileServer;
struct _mwFileProfileData;

inline void _mwFileNoOp(...)
{
}

extern void _mwFileTickEx(bool perform_callbacks);
extern void _mwFileServiceThread();
extern int _mwFilePlatformInit(mwFileInitParam* param);
extern void _mwFilePlatformTick();
extern bool _mwFilePlatformIsInServiceThread();
extern void _mwFilePlatformYieldTimeSlice();
extern void _mwFilePlatformEnumerateProfileData(void (*callback)(_mwFileProfileData*, void*),
                                                void* context);
extern int _mwFilePlatformInterlockedIncrement(volatile int& value);
extern int _mwFilePlatformInterlockedDecrement(volatile int& value);
extern int _mwFileMountInit();
extern int mwFileStringCompareIgnoreCase(const char* left, const char* right);
extern int mwFileRegisterFileServer(mwFileServer& server);
extern int mwFileUnregisterFileServer(mwFileServer& server);

struct mwFileTypeInfo {
};

class mwFileQueryable {
public:
    virtual unsigned char isA(mwFileTypeInfo* type, void*& object)
    {
        const void* const_object;
        if (isA(type, const_object)) {
            object = const_cast<void*>(const_object);
            return true;
        }
        return false;
    }

    virtual unsigned char isA(mwFileTypeInfo*, const void*& object) const
    {
        object = 0;
        return 0;
    }
};

template <class T>
class mwFileClassTypeInfo {
public:
    static mwFileTypeInfo sTypeInfo;
};

template <class T>
mwFileTypeInfo mwFileClassTypeInfo<T>::sTypeInfo;

class mwFileMutex : public OSMutex {
public:
    mwFileMutex();
    ~mwFileMutex();
    void lock();
    void unlock();
};

class mwFileMutexLock {
public:
    explicit mwFileMutexLock(mwFileMutex& value) : mutex(&value)
    {
        mutex->lock();
    }

    ~mwFileMutexLock()
    {
        mutex->unlock();
    }

private:
    mwFileMutex* mutex;
    mwFileMutexLock(const mwFileMutexLock&);
    mwFileMutexLock& operator=(const mwFileMutexLock&);
};

class mwFileCondition : public OSCond {
public:
    mwFileCondition();
    ~mwFileCondition();
    void wait(mwFileMutex& mutex);
    void signal();
};

class mwFileEvent {
public:
    mwFileEvent();
    ~mwFileEvent();
    void wait();
    void reset();
    void set();

private:
    OSMutex mutex;
    OSCond condition;
    unsigned char signaled;
};

union mwFileMutexStorage {
    uptr alignment;
    unsigned char bytes[sizeof(mwFileMutex)];
};

class mwFileMultithreadedMemTraits {
public:
    static void* allocate(size_t size, mwTargetMemAlign alignment, const char* name);
    static void deallocate(void* memory);
    static mwFileMutex* getMutex();

private:
    static mwFileMutexStorage sMutexStorage;
    static mwFileMutex* spMemMutex;
};

inline void* operator new(size_t, void* storage)
{
    return storage;
}

template <class T, int Alignment>
class mwFileMemAllocator : public std::allocator<T> {
public:
    typedef size_t size_type;
    typedef T value_type;
    typedef T* pointer;
    typedef const T* const_pointer;
    typedef T& reference;
    typedef const T& const_reference;

    template <class U>
    struct rebind {
        typedef mwFileMemAllocator<U, Alignment> other;
    };

    mwFileMemAllocator() {}
    template <class U>
    mwFileMemAllocator(const mwFileMemAllocator<U, Alignment>& x) : std::allocator<T>(x) {}

    pointer allocate(size_type n)
    {
        if (n == 0) {
            n = 1;
        }
        return (pointer)mwFileMultithreadedMemTraits::allocate(
            n * sizeof(T), (mwTargetMemAlign)Alignment, "STL allocation");
    }

    void deallocate(pointer p, size_type)
    {
        if (p != 0) {
            mwFileMultithreadedMemTraits::deallocate(p);
        }
    }

    size_type max_size() const { return (size_type)-1 / sizeof(T); }

    void construct(pointer p, const T& x)
    {
        if (p != 0) {
            new (p) T;
            *p = x;
        }
    }
    void destroy(pointer p) { p->~T(); }
};

template <class T>
bool mwFileMemAlloc(T*& memory, size_t size, mwTargetMemAlign alignment, const char* name)
{
    memory = static_cast<T*>(mwFileMultithreadedMemTraits::allocate(size, alignment, name));
    return memory != 0;
}

template <class T, class Allocator>
class circular_buffer {
public:
    circular_buffer(Allocator a) : buffer(a) {}

    void resize(size_t size)
    {
        tail = 0;
        head = 0;
        buffer.resize(size);
    }

    bool full() const;
    bool empty() const { return count == 0; }
    bool push(T value);
    T front();
    void pop();

private:
    std::vector<T, Allocator> buffer;
    size_t head;
    size_t tail;
    size_t count;
};

template <class T, class Allocator>
inline bool circular_buffer<T, Allocator>::full() const
{
    return count == buffer.size();
}

template <class T, class Allocator>
inline bool circular_buffer<T, Allocator>::push(T value)
{
    if (full()) {
        return false;
    }
    buffer[tail] = value;
    tail = (tail + 1) % buffer.size();
    count++;
    return true;
}

template <class T, class Allocator>
inline T circular_buffer<T, Allocator>::front()
{
    T result = buffer[head];
    return result;
}

template <class T, class Allocator>
inline void circular_buffer<T, Allocator>::pop()
{
    head = (head + 1) % buffer.size();
    count--;
}

template <class T>
class mwProducerConsumerQueue {
public:
    mwProducerConsumerQueue() : buffer(mwFileMemAllocator<T, 3>()) {}

    void resize(size_t size);
    void produce(T value);
    bool consumeNonBlocking(T& value);

    mutable mwFileMutex mutex;
    mwFileCondition condition;
    circular_buffer<T, mwFileMemAllocator<T, 3> > buffer;
};

template <class T>
inline void mwProducerConsumerQueue<T>::resize(size_t size)
{
    mwFileMutexLock lock(mutex);
    buffer.resize(size);
}

template <class T>
inline void mwProducerConsumerQueue<T>::produce(T value)
{
    mutex.lock();
    while (buffer.full()) {
        condition.wait(mutex);
    }
    buffer.push(value);
    condition.signal();
    mutex.unlock();
}

template <class T>
inline bool mwProducerConsumerQueue<T>::consumeNonBlocking(T& value)
{
    mwFileMutexLock lock(mutex);
    if (buffer.empty()) {
        return false;
    }
    value = buffer.front();
    buffer.pop();
    condition.signal();
    return true;
}

#endif
