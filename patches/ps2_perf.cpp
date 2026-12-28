#include "runtime/ps2_perf.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <string>
#include <thread>
#include <vector>
#if defined(__linux__)
#include <pthread.h>
#include <sched.h>
#elif defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <algorithm>
#include <cstring>
#include <mutex>
#include <unordered_map>
#endif

namespace ps2_perf
{
    Counters &counters()
    {
        static Counters instance;
        return instance;
    }

    bool enabled()
    {
        static const bool on = std::getenv("PS2X_PERF") != nullptr;
        return on;
    }

    uint64_t nowNs()
    {
        return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
                                         std::chrono::steady_clock::now().time_since_epoch())
                                         .count());
    }

#if defined(_WIN32)
    namespace
    {
        void reportThreadTimes(double seconds); // abaixo, com o amostrador
    }
#endif

    namespace
    {
        // Clock que a CPU está dando agora, estimado por um laço de somas dependentes (~1 por ciclo nos x86-64 de hoje):
        // o melhor de 3 tentativas de ~0,6 ms, para uma troca de thread no meio não contar. Mostra turbo e
        // estrangulamento (energia, calor) ao longo da partida, no Linux e no Windows (PLANO_WINDOWS.md W7).
        double estimateCpuMHz()
        {
            constexpr uint64_t kIterations = 2000000u;
            double best = 1e30;
            for (int attempt = 0; attempt < 3; ++attempt)
            {
                uint64_t x = 0;
                const auto start = std::chrono::steady_clock::now();
                for (uint64_t i = 0; i < kIterations; ++i)
                {
                    x += i;
                    __asm__ volatile("" : "+r"(x)); // a soma fica, uma por volta
                }
                const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - start).count();
                best = std::min(best, ns);
            }
            return kIterations / best * 1000.0;
        }
    }

    void startReporter()
    {
        static bool started = false;
        if (!enabled() || started)
            return;
        started = true;
        std::thread([]
                    {
            Counters &c = counters();
            uint64_t last = nowNs();
            for (;;)
            {
                std::this_thread::sleep_for(std::chrono::seconds(2));
                const uint64_t now = nowNs();
                const double seconds = static_cast<double>(now - last) / 1e9;
                last = now;
                const uint64_t skipped = c.skippedDraws.exchange(0), frames = c.gameFrames.exchange(0), images = c.newImages.load();
                std::fprintf(stderr,
                             "[perf] t=%.1f janela %.1f fps (imagens novas %.1f/s, %.1f ms do fim do campo à janela) | jogo %.1f quadros/s (%.1f sem desenhar; pior intervalo %.0f ms) | vsync %.1f/s | GS ocupado %.0f%% | jogo esperando o GS %.0f%%\n",
                             now / 1e9, c.windowFrames.exchange(0) / seconds, c.newImages.exchange(0) / seconds,
                             images ? c.imageAgeNs.exchange(0) / 1e6 / static_cast<double>(images) : 0.0, frames / seconds, skipped / seconds,
                             c.worstFrameGapNs.exchange(0) / 1e6,
                             c.vsyncs.exchange(0) / seconds, c.gsBusyNs.exchange(0) / (seconds * 1e7),
                             c.eeWaitingGsNs.exchange(0) / (seconds * 1e7));
                const double perFrame = frames ? 1e-6 / static_cast<double>(frames) : 0.0; // ns -> ms per game frame
                std::fprintf(stderr,
                             "[perf] quadro (ms por quadro do jogo): EE esperando VU1 %.1f, EE esperando GS %.1f, VU1 esperando GS %.1f | VU1 ocupada %.1f, GS decodificando %.1f, GSHwWorker %.1f\n",
                             c.eeWaitingVu1Ns.exchange(0) * perFrame, c.eeWaitingFrontNs.exchange(0) * perFrame,
                             c.vu1WaitingFrontNs.exchange(0) * perFrame, c.vu1BusyNs.exchange(0) * perFrame,
                             c.gsDecodeNs.exchange(0) * perFrame, c.hwWorkerBusyNs.exchange(0) * perFrame);
#if defined(_WIN32)
                reportThreadTimes(seconds);
#endif
                std::fprintf(stderr, "[perf] relógio da CPU (estimado): %.0f MHz\n", estimateCpuMHz());
            } })
            .detach();
    }

#if defined(_WIN32)
    namespace
    {
        // W7 (PLANO_WINDOWS.md): amostrador das threads pesadas para o Windows de verdade (sem WPR nem administrador).
        // PS2X_AMOSTRAR=<segundo inicial> (1 = desde o começo): ~100 amostras/s por thread (suspende, lê o RIP), cada
        // uma pesada pelos ciclos de CPU desde a anterior; a cada 10 s regrava amostras_windows.txt na pasta atual.
        // scripts/amostras_windows.py resolve os endereços pelo nm do .exe.
        const char *const kThreadNames[5] = {"GameThread", "VU1Thread", "GSCpuWorker", "GSFrontend", "GSHwWorker"};

        struct Sampler
        {
            std::mutex mutex;
            HANDLE threads[5]{};
        };
        Sampler &sampler()
        {
            static Sampler instance;
            return instance;
        }

        void samplerLoop(unsigned startSeconds)
        {
            Sleep(startSeconds * 1000u);
            std::unordered_map<uint64_t, uint64_t> hits[5];
            uint64_t totals[5]{}, lastCycles[5]{};
            HANDLE lastHandle[5]{};
            DWORD lastDump = GetTickCount();
            const DWORD begin = lastDump;
            for (;;)
            {
                Sleep(10); // ~100 por segundo por thread: suspender custa caro (no Wine, ~30% dos quadros a 500/s)
                HANDLE handles[5];
                {
                    std::lock_guard<std::mutex> lock(sampler().mutex);
                    std::copy(std::begin(sampler().threads), std::end(sampler().threads), handles);
                }
                for (unsigned role = 0; role < 5u; ++role)
                {
                    if (!handles[role] || SuspendThread(handles[role]) == static_cast<DWORD>(-1))
                        continue;
                    CONTEXT context{};
                    context.ContextFlags = CONTEXT_CONTROL;
                    const bool ok = GetThreadContext(handles[role], &context);
                    ResumeThread(handles[role]); // nada que aloque com a thread parada: ela pode ter a trava do heap
                    // Peso = ciclos de CPU desde a amostra anterior (em milhares): esperando, a thread não conta.
                    ULONG64 cycles = 0;
                    uint64_t weight = 1u;
                    if (QueryThreadCycleTime(handles[role], &cycles))
                    {
                        if (handles[role] != lastHandle[role]) // outra thread na vaga: a conta recomeça
                            lastHandle[role] = handles[role], lastCycles[role] = 0u;
                        weight = lastCycles[role] && cycles > lastCycles[role] ? (cycles - lastCycles[role]) / 1000u : 0u;
                        lastCycles[role] = cycles;
                    }
                    if (ok && weight)
                        hits[role][context.Rip] += weight, totals[role] += weight;
                }
                if (GetTickCount() - lastDump < 10000u)
                    continue;
                lastDump = GetTickCount();
                FILE *out = std::fopen("amostras_windows.txt", "w");
                if (!out)
                    continue;
                const char *const *names = kThreadNames;
                std::fprintf(out, "# amostras_windows segundos %.1f\n", (lastDump - begin) / 1000.0);
                for (unsigned role = 0; role < 5u; ++role)
                {
                    std::fprintf(out, "T %s %llu\n", names[role], static_cast<unsigned long long>(totals[role]));
                    for (const auto &[rip, count] : hits[role])
                    {
                        HMODULE module = nullptr;
                        char path[MAX_PATH] = "?";
                        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                               reinterpret_cast<LPCSTR>(rip), &module))
                            GetModuleFileNameA(module, path, MAX_PATH);
                        const char *base = std::strrchr(path, '\\');
                        std::fprintf(out, "%s %llx %llu\n", base ? base + 1 : path,
                                     static_cast<unsigned long long>(rip - reinterpret_cast<uint64_t>(module)),
                                     static_cast<unsigned long long>(count));
                    }
                }
                std::fclose(out);
            }
        }

        // PS2X_PERF no Windows: quanto da janela de 2 s cada thread pesada passou de fato na CPU, e quanto disso no
        // kernel. Separa "roda devagar" (CPU alta, clock baixo ou núcleo disputado), "o Windows tira a thread da CPU"
        // (ocupada no [perf] quadro, mas CPU baixa) e "presa em chamadas ao sistema" (kernel alto).
        void reportThreadTimes(double seconds)
        {
            static uint64_t lastTotal[5]{}, lastKernel[5]{};
            static HANDLE lastHandle[5]{};
            HANDLE handles[5];
            {
                std::lock_guard<std::mutex> lock(sampler().mutex);
                std::copy(std::begin(sampler().threads), std::end(sampler().threads), handles);
            }
            char line[512];
            int used = std::snprintf(line, sizeof(line), "[perf] threads (%% de CPU em %.0f s: total/kernel):", seconds);
            const auto ticks = [](const FILETIME &t) { return (static_cast<uint64_t>(t.dwHighDateTime) << 32) | t.dwLowDateTime; };
            for (unsigned role = 0; role < 5u; ++role)
            {
                FILETIME created, exited, kernel, user;
                if (!handles[role] || !GetThreadTimes(handles[role], &created, &exited, &kernel, &user))
                    continue;
                const uint64_t k = ticks(kernel), total = k + ticks(user); // em 100 ns
                if (handles[role] == lastHandle[role] && used > 0 && used < static_cast<int>(sizeof(line)))
                    used += std::snprintf(line + used, sizeof(line) - used, " %s %.0f/%.0f", kThreadNames[role],
                                          (total - lastTotal[role]) / (seconds * 1e5), (k - lastKernel[role]) / (seconds * 1e5));
                lastHandle[role] = handles[role], lastTotal[role] = total, lastKernel[role] = k;
            }
            std::fprintf(stderr, "%s\n", line);
        }

        // Windows: põe esta thread na lista (PS2X_PERF: tempos de CPU; PS2X_AMOSTRAR: amostrador). Chamada por pinHeavyThread.
        void sampleThread(HeavyThread role)
        {
            const char *setting = std::getenv("PS2X_AMOSTRAR");
            const bool sampling = setting && std::atoi(setting) > 0;
            const unsigned index = static_cast<unsigned>(role);
            if ((!sampling && !enabled()) || index >= 5u)
                return;
            HANDLE self = nullptr;
            if (!DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &self,
                                 THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, 0))
                return;
            static std::once_flag started;
            if (sampling)
                std::call_once(started, [setting] { std::thread(samplerLoop, static_cast<unsigned>(std::atoi(setting))).detach(); });
            std::lock_guard<std::mutex> lock(sampler().mutex);
            if (sampler().threads[index])
                CloseHandle(sampler().threads[index]);
            sampler().threads[index] = self;
        }
    }
#endif

    namespace
    {
        // Os dois trabalhadores do GS (CPU e Vulkan) nunca rodam juntos: o mesmo núcleo.
        unsigned coreSlot(HeavyThread role)
        {
            return role == HeavyThread::GsHwWorker ? static_cast<unsigned>(HeavyThread::GsWorker) : static_cast<unsigned>(role);
        }
    }

    void pinHeavyThread(HeavyThread role)
    {
#if defined(__linux__)
        static const std::vector<int> cores = []
        {
            std::vector<int> firstCpus; // first logical CPU of each physical core, in order
            const char *setting = std::getenv("PS2X_PIN");
            if (setting && setting[0] == '0')
                return firstCpus;
            std::set<std::string> seen;
            cpu_set_t allowed;
            if (sched_getaffinity(0, sizeof(allowed), &allowed) != 0)
                return firstCpus;
            for (int cpu = 0; cpu < CPU_SETSIZE; ++cpu)
            {
                if (!CPU_ISSET(cpu, &allowed))
                    continue;
                std::ifstream file("/sys/devices/system/cpu/cpu" + std::to_string(cpu) + "/topology/thread_siblings_list");
                std::string siblings;
                if (!(file >> siblings))
                    return std::vector<int>{};
                if (seen.insert(siblings).second)
                    firstCpus.push_back(cpu);
            }
            if (firstCpus.size() < 4u)
                firstCpus.clear();
            return firstCpus;
        }();
        if (cores.empty())
            return;
        cpu_set_t set;
        CPU_ZERO(&set);
        CPU_SET(cores[coreSlot(role) % cores.size()], &set);
        pthread_setaffinity_np(pthread_self(), sizeof(set), &set);
#elif defined(_WIN32)
        sampleThread(role);
        // Desligado por padrão no Windows (PS2X_PIN=1 liga): medido num Windows de verdade (08/12, i7-7700HQ, rotina
        // R5), fixar as threads derrubava a primeira luta de 54,8 para 26,9 quadros/s (Sub-Zero 32,6 -> 28,5); no Wine e
        // no Linux ajuda. Ligado, a mesma regra do Linux: um processador lógico por núcleo físico (o menor bit da máscara
        // do núcleo), só com 4+ núcleos; em processador híbrido, os núcleos de desempenho (EfficiencyClass maior) primeiro.
        static const std::vector<DWORD_PTR> cores = []
        {
            std::vector<DWORD_PTR> firstMasks;
            const char *setting = std::getenv("PS2X_PIN");
            if (!setting || setting[0] != '1')
                return firstMasks;
            DWORD length = 0;
            GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &length);
            if (length == 0)
                return firstMasks;
            std::vector<unsigned char> buffer(length);
            if (!GetLogicalProcessorInformationEx(RelationProcessorCore,
                                                  reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX *>(buffer.data()), &length))
                return firstMasks;
            DWORD_PTR processMask = 0, systemMask = 0;
            if (!GetProcessAffinityMask(GetCurrentProcess(), &processMask, &systemMask))
                return firstMasks;
            std::vector<std::pair<int, DWORD_PTR>> found; // (classe de eficiência, máscara de um processador lógico)
            for (DWORD offset = 0; offset < length;)
            {
                const auto *entry = reinterpret_cast<const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX *>(buffer.data() + offset);
                if (entry->Size == 0)
                    break;
                if (entry->Relationship == RelationProcessorCore && entry->Processor.GroupCount >= 1 &&
                    entry->Processor.GroupMask[0].Group == 0)
                {
                    const DWORD_PTR mask = static_cast<DWORD_PTR>(entry->Processor.GroupMask[0].Mask) & processMask;
                    if (mask)
                        found.emplace_back(entry->Processor.EfficiencyClass, mask & (~mask + 1));
                }
                offset += entry->Size;
            }
            std::stable_sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
            for (const auto &item : found)
                firstMasks.push_back(item.second);
            if (firstMasks.size() < 4u)
                firstMasks.clear();
            return firstMasks;
        }();
        // W4 (PLANO_WINDOWS.md): o Windows não estrangula o processo (EcoQoS, relógio de 1 ms ignorado em segundo
        // plano), uma vez. PS2X_PRIO=1 sobe as threads pesadas para acima do normal (a medir no Windows de verdade).
        static const bool raisePriority = []
        {
#if defined(PROCESS_POWER_THROTTLING_CURRENT_VERSION) && defined(PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION)
            // Pela tabela do kernel32, não pela declaração: o WinLibs do instalador compila para o Windows 7
            // (_WIN32_WINNT 0x0601, sem SetProcessInformation no cabeçalho), e o Windows 7 não tem a função.
            using SetInformation = BOOL(WINAPI *)(HANDLE, PROCESS_INFORMATION_CLASS, LPVOID, DWORD);
            if (const auto set = reinterpret_cast<SetInformation>(reinterpret_cast<void *>(
                    GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "SetProcessInformation"))))
            {
                PROCESS_POWER_THROTTLING_STATE state{};
                state.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
                state.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED | PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION;
                state.StateMask = 0; // os dois desligados
                set(GetCurrentProcess(), ProcessPowerThrottling, &state, sizeof(state));
            }
#endif
            const char *setting = std::getenv("PS2X_PRIO");
            return setting && setting[0] == '1';
        }();
        if (raisePriority)
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
        if (cores.empty())
            return;
        SetThreadAffinityMask(GetCurrentThread(), cores[coreSlot(role) % cores.size()]);
#else
        (void)role;
#endif
    }
}
