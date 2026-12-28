#include "ps2_vu1_thread.h"
#include "runtime/ps2_perf.h"
#include "gs/fast_mutex.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <immintrin.h>
#if defined(_WIN32)
#include <intrin.h> // __readgsqword
#endif
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <pthread.h>
#include <thread>
#include <vector>

bool ps2SkipDraw(); // EeScheduler.cpp: this frame is late, play it without drawing it

namespace ps2_vu1_thread
{
    namespace
    {
        enum class Draw : uint8_t { Same, On, Off };
        struct Job
        {
            std::vector<uint8_t> data;
            uint32_t fbrst = 0u;
            Draw draw = Draw::Same;
        };
        // MKSM sends each frame's draws in one list (0.3-3 MB, 119-144 KB in the menus) and two of 32 bytes.
        constexpr uint32_t kFrameListBytes = 64u << 10;

        Hooks g_hooks;
        std::thread g_thread;
        FastMutex g_mutex; // fast_mutex.h: SRWLOCK and CONDITION_VARIABLE on Windows
        FastCondVar g_work, g_idle;
        std::deque<Job> g_jobs;
        std::vector<std::vector<uint8_t>> g_spare; // reused job buffers
        bool g_busy = false, g_stop = false, g_running = false;
        std::atomic<bool> g_pending{false}; // queue not empty or a job running: sync's fast path
        std::atomic<uint32_t> g_stopBits{0u};
        std::atomic<bool> g_stopBitsNew{false};
#if defined(_WIN32)
        // onWorker() runs on every GS CSR poll (gsAsyncDrain); a thread_local there is MinGW's emulated TLS, a call
        // through pthread_getspecific each time. The thread id sits in the TEB (gs:[0x48] on x64).
        std::atomic<unsigned long> g_workerTid{0u};
        inline unsigned long currentTid() { return static_cast<unsigned long>(__readgsqword(0x48)); }
#else
        thread_local bool t_worker = false;
#endif
        uint32_t g_jobFbrst = 0u; // VU1 thread only
        bool g_drawOff = false;   // VU1 thread only

        // Windows: the EE hands the VU1 a job and waits for it several times a frame, and a sleep on the condition
        // variable costs a wake through the kernel scheduler each time (tens of microseconds, more from a deep
        // C-state). A short spin first, as the GS frontend does (gs_async.cpp), catches most hand-offs awake.
        // Linux keeps sleeping right away (futex wakes are cheap and the frame times there are the reference).
        template <typename Ready>
        bool spinBriefly(Ready ready)
        {
#if defined(_WIN32)
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::microseconds(100);
            for (;;)
            {
                for (int i = 0; i < 64; ++i)
                {
                    if (ready())
                        return true;
                    _mm_pause();
                }
                if (std::chrono::steady_clock::now() >= deadline)
                    return ready();
            }
#else
            return ready();
#endif
        }

        void loop()
        {
            pthread_setname_np(pthread_self(), "VU1Thread"); // PS2X_PROFILE_THREAD picks threads by name
            ps2_perf::pinHeavyThread(ps2_perf::HeavyThread::Vu1);
#if defined(_WIN32)
            g_workerTid.store(currentTid(), std::memory_order_relaxed);
#else
            t_worker = true;
#endif
            std::unique_lock<FastMutex> lock(g_mutex);
            while (true)
            {
                if (g_jobs.empty() && !g_stop)
                {
                    lock.unlock();
                    spinBriefly([] { return g_pending.load(std::memory_order_acquire); });
                    lock.lock();
                }
                g_work.wait(lock, [] { return g_stop || !g_jobs.empty(); });
                if (g_jobs.empty())
                    break;
                Job job = std::move(g_jobs.front());
                g_jobs.pop_front();
                g_busy = true;
                lock.unlock();
                g_jobFbrst = job.fbrst;
                if (job.draw != Draw::Same)
                    g_hooks.drawSwitch(g_drawOff = job.draw == Draw::Off);
                const uint64_t start = ps2_perf::enabled() ? ps2_perf::nowNs() : 0u;
                g_hooks.processVif1(job.data.data(), static_cast<uint32_t>(job.data.size()));
                if (start)
                    ps2_perf::counters().vu1BusyNs.fetch_add(ps2_perf::nowNs() - start, std::memory_order_relaxed);
                lock.lock();
                g_busy = false;
                job.data.clear();
                if (g_spare.size() < 8u)
                    g_spare.push_back(std::move(job.data));
                if (g_jobs.empty())
                {
                    g_pending.store(false, std::memory_order_release);
                    g_idle.notify_all();
                }
            }
        }
    }

    bool enabled()
    {
        static const bool on = []
        {
            const char *setting = std::getenv("PS2X_VU1_THREAD");
            return !(setting && setting[0] == '0');
        }();
        return on && g_running;
    }

    void start(Hooks hooks)
    {
        if (g_running)
            return;
        const char *setting = std::getenv("PS2X_VU1_THREAD");
        if (setting && setting[0] == '0')
            return;
        g_hooks = std::move(hooks);
        g_stop = false;
        g_running = true;
        g_thread = std::thread(loop);
    }

    void stop()
    {
        if (!g_running)
            return;
        {
            std::lock_guard<FastMutex> lock(g_mutex);
            g_stop = true;
        }
        g_work.notify_all();
        g_thread.join();
        g_running = false;
    }

    bool onWorker()
    {
#if defined(_WIN32)
        return currentTid() == g_workerTid.load(std::memory_order_relaxed);
#else
        return t_worker;
#endif
    }

    namespace
    {
        Job newJob(size_t size)
        {
            Job job;
            job.fbrst = g_hooks.readFbrst ? g_hooks.readFbrst() : 0u;
            if (size >= kFrameListBytes)
                job.draw = ps2SkipDraw() ? Draw::Off : Draw::On;
            std::lock_guard<FastMutex> lock(g_mutex);
            if (!g_spare.empty())
            {
                job.data = std::move(g_spare.back());
                g_spare.pop_back();
            }
            return job;
        }
        void push(Job &&job)
        {
            {
                std::lock_guard<FastMutex> lock(g_mutex);
                g_jobs.push_back(std::move(job));
                g_pending.store(true, std::memory_order_release);
            }
            g_work.notify_one();
        }
    }

    void submit(const uint8_t *data, uint32_t size)
    {
        if (size == 0u)
            return;
        Job job = newJob(size);
        job.data.assign(data, data + size);
        push(std::move(job));
    }

    void submit(std::vector<uint8_t> &data)
    {
        if (data.empty())
            return;
        Job job = newJob(data.size());
        job.data.swap(data);
        push(std::move(job));
    }

    void sync()
    {
        if (!g_running || onWorker())
            return;
        if (g_pending.load(std::memory_order_acquire))
        {
            const uint64_t start = ps2_perf::enabled() ? ps2_perf::nowNs() : 0u;
            // g_pending drops (release) only when the queue is empty and the job finished, the same moment the
            // wait below would see; spinning on it skips the sleep when the VU1 is about to finish.
            if (!spinBriefly([] { return !g_pending.load(std::memory_order_acquire); }))
            {
                std::unique_lock<FastMutex> lock(g_mutex);
                g_idle.wait(lock, [] { return g_jobs.empty() && !g_busy; });
            }
            if (start)
                ps2_perf::counters().eeWaitingVu1Ns.fetch_add(ps2_perf::nowNs() - start, std::memory_order_relaxed);
        }
        if (g_stopBitsNew.exchange(false, std::memory_order_acq_rel) && g_hooks.applyStopBits)
            g_hooks.applyStopBits(g_stopBits.load(std::memory_order_relaxed));
    }

    bool drawOff()
    {
        return g_drawOff;
    }

    uint32_t jobFbrst()
    {
        return g_jobFbrst;
    }

    void noteStopBits(uint32_t bits)
    {
        g_stopBits.store(bits, std::memory_order_relaxed);
        g_stopBitsNew.store(true, std::memory_order_release);
    }
}
