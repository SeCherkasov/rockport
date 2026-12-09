#pragma once

#include <cstddef>

namespace nfs::sim {

// The loading interface is embedded at +0x50 in the online game. Only the
// phase used by its state transition is described here.
struct __attribute__((may_alias)) OnlineWorldLoading {
    std::byte unk_00[0x18];
    volatile int phase;

    int Step(int state);

private:
    int AdvanceWorld();
    bool CanShowResults();
};

struct __attribute__((may_alias)) OnlineGameWorld {
    std::byte unk_00[0x50];
    OnlineWorldLoading loading;

    void OnWorldLoaded();
};

static_assert(offsetof(OnlineWorldLoading, phase) == 0x18);
static_assert(sizeof(OnlineWorldLoading) == 0x1c);
static_assert(offsetof(OnlineGameWorld, loading) == 0x50);
static_assert(sizeof(OnlineGameWorld) == 0x6c);  // Known prefix, not full object.

}  // namespace nfs::sim
