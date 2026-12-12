#pragma once

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
#else
    #include <pthread.h>
#endif

// ============================================================================
// Platform Abstraction Layer (PAL): Native Win32 API vs. POSIX pthreads
// ============================================================================

class Mutex
{
private:
#ifdef _WIN32
    CRITICAL_SECTION cs;
#else
    pthread_mutex_t mutex;
#endif
    friend class ConditionVariable;

public:
    Mutex()
    {
#ifdef _WIN32
        InitializeCriticalSection(&cs);
#else
        pthread_mutex_init(&mutex, nullptr);
#endif
    }

    ~Mutex()
    {
#ifdef _WIN32
        DeleteCriticalSection(&cs);
#else
        pthread_mutex_destroy(&mutex);
#endif
    }

    // Non-copyable, non-movable synchronization primitive
    Mutex(const Mutex&) = delete;
    Mutex& operator=(const Mutex&) = delete;

    void lock()
    {
#ifdef _WIN32
        EnterCriticalSection(&cs);
#else
        pthread_mutex_lock(&mutex);
#endif
    }

    void unlock()
    {
#ifdef _WIN32
        LeaveCriticalSection(&cs);
#else
        pthread_mutex_unlock(&mutex);
#endif
    }
};

class ConditionVariable
{
private:
#ifdef _WIN32
    CONDITION_VARIABLE cond;
#else
    pthread_cond_t cond;
#endif

public:
    ConditionVariable()
    {
#ifdef _WIN32
        InitializeConditionVariable(&cond);
#else
        pthread_cond_init(&cond, nullptr);
#endif
    }

    ~ConditionVariable()
    {
#ifndef _WIN32
        pthread_cond_destroy(&cond);
#endif
    }

    ConditionVariable(const ConditionVariable&) = delete;
    ConditionVariable& operator=(const ConditionVariable&) = delete;

    void wait(Mutex& mtx)
    {
#ifdef _WIN32
        SleepConditionVariableCS(&cond, &(mtx.cs), INFINITE);
#else
        pthread_cond_wait(&cond, &(mtx.mutex));
#endif
    }

    void signal()
    {
#ifdef _WIN32
        WakeConditionVariable(&cond);
#else
        pthread_cond_signal(&cond);
#endif
    }

    void broadcast()
    {
#ifdef _WIN32
        WakeAllConditionVariable(&cond);
#else
        pthread_cond_broadcast(&cond);
#endif
    }
};

class KernelThread
{
public:
    using ThreadFunc = void* (*)(void*);

private:
#ifdef _WIN32
    HANDLE handle = nullptr;
    struct ThreadTrampoline
    {
        ThreadFunc fn;
        void* arg;
    };
    static DWORD WINAPI win32Entry(LPVOID param)
    {
        auto* data = static_cast<ThreadTrampoline*>(param);
        ThreadFunc fn = data->fn;
        void* arg = data->arg;
        delete data;
        fn(arg);
        return 0;
    }
#else
    pthread_t thread{};
    bool active = false;
#endif

public:
    KernelThread() = default;

    ~KernelThread()
    {
        join();
    }

    bool start(ThreadFunc fn, void* arg)
    {
#ifdef _WIN32
        auto* data = new ThreadTrampoline{fn, arg};
        handle = CreateThread(nullptr, 0, &KernelThread::win32Entry, data, 0, nullptr);
        if (!handle)
        {
            delete data;
            return false;
        }
        return true;
#else
        if (pthread_create(&thread, nullptr, fn, arg) == 0)
        {
            active = true;
            return true;
        }
        return false;
#endif
    }

    void join()
    {
#ifdef _WIN32
        if (handle)
        {
            WaitForSingleObject(handle, INFINITE);
            CloseHandle(handle);
            handle = nullptr;
        }
#else
        if (active)
        {
            pthread_join(thread, nullptr);
            active = false;
        }
#endif
    }
};