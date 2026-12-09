#pragma once

#include <cstddef>

namespace nfs::audio {

struct __attribute__((may_alias)) SampleRegistry {
    static constexpr unsigned inlineCapacity = 25;

    void* dispatch;
    void** samples;
    unsigned capacity;
    unsigned count;
    void* inlineSamples[inlineCapacity];
};

static_assert(offsetof(SampleRegistry, samples) == 4);
static_assert(offsetof(SampleRegistry, capacity) == 8);
static_assert(offsetof(SampleRegistry, count) == 0xc);
static_assert(offsetof(SampleRegistry, inlineSamples) == 0x10);
static_assert(sizeof(SampleRegistry) == 0x74);

inline constexpr unsigned sampleRegistryCount = 3;
inline constexpr bool IsSampleCategory(unsigned category) {
    return category < sampleRegistryCount;
}

SampleRegistry* SampleRegistries();
inline SampleRegistry* FindSampleRegistry(unsigned category) {
    return IsSampleCategory(category) ? SampleRegistries() + category : nullptr;
}

}  // namespace nfs::audio
