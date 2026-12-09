#pragma once

#include <cstddef>

#include "core/original.h"

#include "game/math/sampling/average.h"

namespace nfs::ai {

struct PidError {
    using Channel = math::Average;

    Channel stepHistory;
    Channel integralHistory;
    Channel derivativeHistory;
    unsigned scaleWord;
    unsigned currentSampleWord;
    unsigned previousSampleWord;

    PidError* Initialize(unsigned capacity, const unsigned& derivativeCapacity,
                         const unsigned& scale);
    void Destroy();
    static PidError* NFS_THISCALL Delete(PidError* self, unsigned flags);
    void Record(unsigned sampleWord, unsigned stepWord,
                unsigned char disableDerivative, unsigned char disableIntegral);
    math::Calculation Integral() const;

private:
    struct Lifetime {
        PidError* error;
        unsigned capacity;
        const volatile unsigned* derivativeCapacity;
        const volatile unsigned* scale;
        int stage;
    };
    static void ConstructChannels(void* payload);
    static void DestroyChannels(void* payload);
    static void ReleaseChannel(void* payload);
    static void UnwindChannels(void* payload);
};

#if !defined(__x86_64__)
static_assert(sizeof(PidError::Channel) == 0x28);
static_assert(offsetof(PidError::Channel, sum) == 0x8);
static_assert(offsetof(PidError::Channel, count) == 0x6);
static_assert(offsetof(PidError::Channel, ring) == 0x10);
static_assert(offsetof(PidError::Channel, inlineSamples) == 0x14);
static_assert(sizeof(PidError) == 0x84);
static_assert(offsetof(PidError, stepHistory) == 0x0);
static_assert(offsetof(PidError, integralHistory) == 0x28);
static_assert(offsetof(PidError, derivativeHistory) == 0x50);
static_assert(offsetof(PidError, scaleWord) == 0x78);
static_assert(offsetof(PidError, currentSampleWord) == 0x7c);
static_assert(offsetof(PidError, previousSampleWord) == 0x80);

#endif
}  // namespace nfs::ai
