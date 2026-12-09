#include "game/math/calculation.h"
#pragma once

#include "game/math/sampling/average.h"

namespace nfs::math {

// A time-limited ring: timestamps expire samples independently of its cursor.
struct __attribute__((may_alias)) AverageWindow {
    Average samples;
    unsigned durationBits;
    int oldest;
    float* timestamps;
    unsigned timestampBytes;

    AverageWindow* Initialize(const unsigned& durationWord, unsigned rateBits);
    void Destroy();
    // Scalar delete: destroy first, optionally free storage, return original self.
    static void* NFS_THISCALL Delete(void* self, unsigned flags);
    void Reset(unsigned valueBits);
    void Record(unsigned valueBits, unsigned stampBits);
    ::nfs::math::Calculation OldestValue() const;
    ::nfs::math::Calculation OldestTimestamp() const;

private:
    struct Lifetime;
    static void ConstructStorage(void* payload);
    static void ReleaseStorage(void* payload);
    static void DestroySamples(void* payload);
};

#if !defined(__x86_64__)
static_assert(sizeof(AverageWindow) == 0x38);
static_assert(offsetof(AverageWindow, samples) == 0x00);
static_assert(offsetof(AverageWindow, durationBits) == 0x28);
static_assert(offsetof(AverageWindow, oldest) == 0x2c);
static_assert(offsetof(AverageWindow, timestamps) == 0x30);
static_assert(offsetof(AverageWindow, timestampBytes) == 0x34);
#else
static_assert(sizeof(AverageWindow) == 0x50);
static_assert(offsetof(AverageWindow, durationBits) == 0x38);
static_assert(offsetof(AverageWindow, timestamps) == 0x40);
#endif

}  // namespace nfs::math
