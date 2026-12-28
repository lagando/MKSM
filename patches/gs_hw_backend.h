#pragma once
// Track F (PLANO_DESEMPENHO): a conventional GPU renderer that batches primitives into plain
// draws instead of emulating the GS pixel by pixel.
//   PS2X_GS_HW=count  pass-through that counts the batches such a renderer would issue (F1).
//   PS2X_GS_HW=1      draws on the GPU; a GSCpuBackend without its GPU path stays the VRAM
//                     mirror for transfers, CLUT, reads and presentation.
#include "runtime/gs/gs_backend.h"

#include <cstdint>
#include <memory>
#include <mutex>
#include "fast_mutex.h"
#include "runtime/gs/gs_run.h"

class GSCpuBackend;

// Mipmap per pixel in the default renderer (gs_tiles.comp): the frontend keeps TEX0 at level 0
// and marks TEX1 bit 10 (unused by the GS) for the backend. Off with PS2X_MIP_PIXEL=0 and
// while the batching renderer draws (it still takes one level per primitive).
bool gsMipPerPixel();

// Whichever renderer draws the game keeps its finished pictures for the window, so a frame can be played without being drawn
// (ps2SkipDraw, EeScheduler.cpp). gsFrameBegins runs on the GS thread, in stream order.
bool gsCanDropFrames();
void gsFrameBegins(bool drawn);

// Set by the window while it asks for a picture (GS::latchHostPresentationFrame): it keeps the last one, so Present may answer
// "the same" with an empty frame that has a size, instead of converting it again 60 times a second.
inline bool g_gsWindowKeepsPicture = false;

class GSHwBackend final : public GSRasterBackend, public GSRunSink
{
public:
    enum class Mode
    {
        Count,
        Render
    };

    // Count wraps any backend; Render needs a GSCpuBackend (its GPU path gets disabled).
    GSHwBackend(GSRasterBackend &inner, Mode mode);
    ~GSHwBackend() override;

    // Reads PS2X_GS_HW; returns inner unchanged when it is unset or the GPU is unavailable.
    static std::unique_ptr<GSRasterBackend> WrapFromEnvironment(std::unique_ptr<GSRasterBackend> inner);
    // The renderer drawing the game (0 = none), for the window's Graphics menu.
    static GSHwBackend *Active();
    uint32_t Scale() const;
    // Internal resolution 1-4 while the game runs: the targets go back to the mirror and are
    // rebuilt from it at the new scale. Call from the window thread.
    void SetScale(uint32_t scale);

    struct Stats
    {
        uint64_t primitives = 0, batches = 0, frames = 0;
        uint64_t breaksTarget = 0, breaksTexture = 0, breaksBlend = 0, breaksTest = 0, breaksOther = 0;
        uint64_t feedback = 0;  // primitives that sample their own target
        uint64_t fallback = 0;  // primitives the GPU path cannot draw (sent to the CPU mirror)
        uint64_t downloads = 0; // surface -> mirror copies (each waits for the GPU)
    };
    const Stats &stats() const { return m_stats; }
    void report() const;
    bool ready() const;
    // After the mirror was replaced behind our back (replay restore): drop all GPU copies.
    void InvalidateAll();
    GSRasterBackend &inner() { return m_inner; } // the CPU backend (save state reaches its VRAM through it)

    // Draw skip: nothing will be drawn on the current frame page, so the window must not get it.
    void DropFrame();
    // The window is showing the copies taken as each frame ends, not whatever page the display points at.
    bool ShowsFrameCopies() const;

    void Initialize(uint8_t *vram, uint32_t vramSize) override;
    void Reset() override;
    void Submit(const GSPrimitiveBatch &batch) override;
    void SubmitRun(const GSRun &run) override;
    void Kick(); // nothing more for now: the drawing thread takes what is queued without waiting for a good amount
    void LoadClut(const GSTex0Reg &tex0, const GSTexClutReg &texclut) override;
    void BeginTransfer(const GSTransferCommand &command) override;
    void UploadImage(const uint8_t *data, uint32_t sizeBytes) override;
    void Flush() override;
    void TextureFlush() override;
    void Sync(GSSyncReason reason) override;
    PresentationFrame Present(const GSPresentationRequest &request) override;
    bool ClearFramebuffer(const GSContext &context, uint32_t rgba) override;
    uint32_t ConsumeLocalToHostBytes(uint8_t *dst, uint32_t maxBytes) override;
    uint32_t ReadVram(uint32_t psm, uint32_t base, uint32_t bw, uint32_t x, uint32_t y) const override;
    void WriteVram(uint32_t psm, uint32_t base, uint32_t bw, uint32_t x, uint32_t y, uint32_t value) override;
    void SnapshotVram(std::vector<uint8_t> &out) const override;
    GSTransferSnapshot GetTransferSnapshot() const override;

private:
    struct Key
    {
        uint64_t target = 0, texture = 0, blend = 0, test = 0, other = 0;
    };
    struct Renderer; // Vulkan state (gs_hw_backend.cpp)
    // PS2X_GS_HW_THREAD=1 (the game runner turns it on with 4+ hardware threads): draws, CLUT loads, transfers and flushes run in order on a thread
    // of their own (GSHwWorker), so decoding the GS and drawing overlap. Calls that read state
    // back wait for what was queued before them; Present is a marker in the stream.
    struct Async;

    void countBatch(const GSPrimitiveBatch &batch);
    void submitNow(const GSPrimitiveBatch &batch);
    void runNow(const GSRun &run);
    void loadClutNow(const GSTex0Reg &tex0, const GSTexClutReg &texclut);
    void beginTransferNow(const GSTransferCommand &command);
    void uploadImageNow(const uint8_t *data, uint32_t sizeBytes);
    void flushNow();
    void syncNow(GSSyncReason reason);
    void presentNow(const GSPresentationRequest &request);
    PresentationFrame presentFallback(const GSPresentationRequest &request);
    bool onPresentThread() const; // the window, which never waits on the renderer
    void invalidateAllLocked(); // InvalidateAll with m_lock held and the queue idle
    void waitIdle() const;
    void workerLoop();
    template <typename F>
    void enqueue(F &&fill, uint32_t weight = 1u);

    GSRasterBackend &m_inner;
    std::unique_ptr<GSRasterBackend> m_owned;
    Mode m_mode;
    Key m_last{};
    bool m_open = false;
    Stats m_stats{};
    std::unique_ptr<Renderer> m_renderer;
    mutable FastRecursiveMutex m_lock;
    std::unique_ptr<Async> m_async;
};
