#pragma once

#include "iop_cpu.h"
#include "iop_memory.h"

#include <array>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace ps2x::iop::detail
{
    // x86-64 recompiler for straight runs of simple R3000 instructions (ALU, HI/LO reads,
    // loads and stores that hit RAM). Branches, jumps, COP0, MULT/DIV, overflow traps,
    // LWL/LWR/SWL/SWR and anything that touches hardware stay in the interpreter: a block
    // stops before them, and a load or store outside RAM or misaligned leaves the block
    // at that instruction with the state the interpreter would have there. The R3000 load
    // delay is resolved at compile time with the interpreter's own rule.
    //
    // The caller enters only where nothing can interrupt mid-block: no pending load, no
    // branch delay slot, no deliverable interrupt, no due DMA or guest callback. Then the
    // only things an instruction here changes are RAM and registers.
    //
    // PS2X_IOP_JIT=0 disables it.
    struct IopSaveStateAccess;
    class IopJit
    {
        friend struct IopSaveStateAccess;
    public:
        explicit IopJit(IopMemory &memory);
        ~IopJit();
        IopJit(const IopJit &) = delete;
        IopJit &operator=(const IopJit &) = delete;

        [[nodiscard]] bool enabled() const noexcept { return m_enabled; }
        // Runs one block at cpu.pc of at most maxInstructions; returns how many ran (0: none).
        uint32_t run(IopCpuState &cpu, uint32_t maxInstructions);

#if defined(_WIN32)
        // The emitted blocks are System V. A Microsoft-ABI function calling one saves and restores xmm6-15 (20 movaps)
        // per call, once per block in run (Wine, heavy fight: IopJit::run 3.4 ms per frame against 1.7 on Linux). The
        // IOP loop (runCpu, System V on Windows) calls find and the block itself; GCC cannot make run System V (it
        // has exception cleanups, and MinGW rejects .seh_handlerdata in a sysv_abi function).
        using BlockFn = uint32_t(__attribute__((sysv_abi)) *)(IopCpuState *cpu, uint8_t *ram, uint8_t *owned);
        BlockFn find(IopCpuState &cpu, uint32_t maxInstructions); // run without the call: null when run returns 0
        uint8_t *ram() { return m_memory.ramData(); }
        uint8_t *owned() { return m_memory.ownedData(); }
#endif

    private:
        #if defined(_WIN32)
#else
        using BlockFn = uint32_t (*)(IopCpuState *cpu, uint8_t *ram, uint8_t *owned);
#endif
        struct Block
        {
            BlockFn fn = nullptr; // null: no block starts here
            uint32_t length = 0;
            std::vector<uint32_t> words; // the code it was compiled from
        };

        Block compile(uint32_t phys);
        const Block *lookUp(uint32_t phys, const uint8_t *ram); // the block for the code now at phys, compiled if needed
        void clear();

        IopMemory &m_memory;
        bool m_enabled = false;
        uint8_t *m_arena = nullptr;
        size_t m_arenaUsed = 0;
        std::unordered_map<uint32_t, Block> m_blocks; // a node never moves: m_recent points into it
        // In front of the map, by address: the IOP enters the same few hundred blocks over and over, and the map's walk was
        // ~7% of the game thread.
        struct Recent
        {
            uint32_t phys = ~0u;
            const Block *block = nullptr;
        };
        std::array<Recent, 2048> m_recent{};
    };
}
