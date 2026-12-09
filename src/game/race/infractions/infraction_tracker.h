#pragma once

#include <cstddef>

namespace nfs::race {

// Only the observed prefix is modeled; no total allocation size is assumed.
struct __attribute__((may_alias)) InfractionTracker {
    unsigned occurredKinds;
    unsigned reportCount;
    unsigned char observedFlags[3];

    static InfractionTracker* Current();
    static InfractionTracker* Create();
    static void DestroyCurrent();

    unsigned OccurredKinds() const;
    void Clear();
    bool HasAny(unsigned mask) const;
    unsigned CountKinds() const;
    void Report(unsigned kind);
    void SetObservedFlag(unsigned index, unsigned kind, unsigned char on);
};
static_assert(offsetof(InfractionTracker, occurredKinds) == 0);
static_assert(offsetof(InfractionTracker, reportCount) == 4);
static_assert(offsetof(InfractionTracker, observedFlags) == 8);
static_assert(sizeof(InfractionTracker) == 0xc);
static_assert(sizeof(InfractionTracker*) == 4);

}  // namespace nfs::race
