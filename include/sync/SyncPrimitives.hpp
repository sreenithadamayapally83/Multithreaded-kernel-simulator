#pragma once

#include <pthread.h>

class Mutex
{
private:
    pthread_mutex_t mutex;
    friend class ConditionVariable; // Allows CV to access internal raw mutex

public:
    Mutex()
    {
        pthread_mutex_init(&mutex, nullptr);
    }

    ~Mutex()
    {
        pthread_mutex_destroy(&mutex);
    }

    void lock()
    {
        pthread_mutex_lock(&mutex);
    }

    void unlock()
    {
        pthread_mutex_unlock(&mutex);
    }
};

class ConditionVariable
{
private:
    pthread_cond_t cond;

public:
    ConditionVariable()
    {
        pthread_cond_init(&cond, nullptr);
    }

    ~ConditionVariable()
    {
        pthread_cond_destroy(&cond);
    }

    void wait(Mutex& mtx)
    {
        pthread_cond_wait(&cond, &(mtx.mutex));
    }

    void signal()
    {
        pthread_cond_signal(&cond);
    }

    void broadcast()
    {
        pthread_cond_broadcast(&cond);
    }
};