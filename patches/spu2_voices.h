#pragma once

#include <cstddef>
#include <cstdint>

namespace ps2x::savestate { class Writer; class Reader; }

namespace ps2x::iop::detail
{
    // IOP side: 16-bit register accesses in 0x1F900000-0x1F9007FF. spu2Read16 answers only
    // the registers the voices own (ENVX, NAX, ENDX); the rest keep the stored value.
    void spu2Write16(uint32_t phys, uint16_t value);
    [[nodiscard]] bool spu2Read16(uint32_t phys, uint16_t &value);
    // A non-AutoDMA transfer to sound RAM at the core's TSA.
    void spu2DmaWrite(int core, const uint8_t *data, size_t bytes);
    // Deterministic mode (MKSM_DETERMINISTICO=1): the IOP advances the voices to its cycle count (end of each
    // runCycles); otherwise a no-op and the audio thread advances them as it mixes.
    void spu2AdvanceCycles(uint64_t iopCycle);
    // Debug save state: sound RAM, voices and cores.
    void spu2SaveState(ps2x::savestate::Writer &w);
    void spu2LoadState(ps2x::savestate::Reader &r);
}
