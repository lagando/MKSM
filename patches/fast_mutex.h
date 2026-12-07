#pragma once
// Locks and condition variables for hot paths. On Windows (MinGW, posix thread model) std::mutex,
// std::recursive_mutex and std::condition_variable are winpthreads: every lock also asks pthread_self (emulated
// TLS) and every wait or wake goes through its semaphores (~5% of the GS threads in the profile; the VU1 and GS
// hand-offs, several per frame, paid the kernel each time). SRWLOCK and CONDITION_VARIABLE are far cheaper.
// Elsewhere these are the std types, unchanged. Lockable: work with std::lock_guard and std::unique_lock.
// The Windows calls live in gs_hw_backend.cpp: windows.h here would reach ps2_runtime.cpp, whose raylib names
// (CloseWindow, ShowCursor...) clash with it (ARQUITETURA.md, Windows).
#include <condition_variable>
#include <mutex>

#if defined(_WIN32)
#include <atomic>

class FastRecursiveMutex
{
public:
    void lock();
    bool try_lock();
    void unlock();

private:
    void *m_srw = nullptr;            // an SRWLOCK (one pointer; SRWLOCK_INIT is null)
    std::atomic<unsigned long> m_owner{0}; // thread id of the holder; only the holder sees its own id
    unsigned m_count = 0;
};

class FastMutex
{
public:
    FastMutex() = default;
    FastMutex(const FastMutex &) = delete;
    FastMutex &operator=(const FastMutex &) = delete;
    void lock();
    bool try_lock();
    void unlock();

private:
    friend class FastCondVar;
    void *m_srw = nullptr; // an SRWLOCK
};

class FastCondVar
{
public:
    FastCondVar() = default;
    FastCondVar(const FastCondVar &) = delete;
    FastCondVar &operator=(const FastCondVar &) = delete;
    void notify_one();
    void notify_all();
    void wait(std::unique_lock<FastMutex> &lock); // may wake spuriously, like the std one
    template <typename Pred>
    void wait(std::unique_lock<FastMutex> &lock, Pred pred)
    {
        while (!pred())
            wait(lock);
    }

private:
    void *m_cv = nullptr; // a CONDITION_VARIABLE (CONDITION_VARIABLE_INIT is null)
};
#else
using FastRecursiveMutex = std::recursive_mutex;
using FastMutex = std::mutex;
using FastCondVar = std::condition_variable;
#endif
