#pragma once
// Triangles that share one state, sent together. Each one used to go to the drawing thread with its whole state (312 bytes
// built, locked, queued and compared again, ~29 000 times a frame in a heavy fight). A run has the state once, each vertex
// once (strips share them) and three indices per triangle. The result is the one of Submit for each triangle, in order.
#include "runtime/gs/gs_types.h"

#include <cstdint>

struct GSRun
{
    static constexpr uint32_t kMaxTriangles = 512u;

    const GSDrawState *state = nullptr;
    const GSVertex *vertices = nullptr;
    const uint16_t *indices = nullptr;
    uint32_t vertexCount = 0, triangles = 0;

    // Triangle i as the batch Submit takes; batch.state must already be *state.
    void triangle(uint32_t i, GSPrimitiveBatch &batch) const
    {
        for (uint32_t k = 0; k < 3u; ++k)
            batch.vertices[k] = vertices[indices[i * 3u + k]];
        batch.vertexCount = 3u;
    }
};

// Implemented by the backends that take runs.
class GSRunSink
{
public:
    virtual ~GSRunSink() = default;
    virtual void SubmitRun(const GSRun &run) = 0;
};
