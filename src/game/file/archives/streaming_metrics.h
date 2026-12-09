#pragma once
#include "game/math/calculation.h"
namespace nfs::file {
struct SolidOperationMetrics {
    volatile float &peak, &total, &otherTotal, &combined;
    volatile unsigned& calls;
};
void RecordSolidOperation(SolidOperationMetrics, math::Calculation elapsed, bool detach);
void RecordSolidLookup(volatile float& total, math::Calculation elapsed);
void RecordChunkRelocation(volatile float& totalSeconds, volatile float& totalBytes,
                           math::Calculation seconds, const volatile int& bytes);
class StreamingMetricClock {
public:
    virtual unsigned Now() = 0;
    virtual float Scale() = 0;
    virtual void Initialize() = 0;
    virtual ~StreamingMetricClock() = default;
};
class ChunkRelocationServices : public StreamingMetricClock {
public:
    virtual void Unload(void* chunks, unsigned bytes, unsigned context) = 0;
    virtual void Load(void* chunks, unsigned bytes, unsigned context) = 0;
};
// The byte count and displacement remain borrowed across unload/clock calls.
// The original source word used as ticker scratch is a separate native local.
void RelocateStreamedChunks(unsigned char* chunks, const volatile int& bytes,
    const volatile int& distance, unsigned context, volatile float& totalSeconds,
    volatile float& totalBytes, ChunkRelocationServices&);
}
