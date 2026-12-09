#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

// Only the counter suffix observed by 5669B0. No full object size or base
// relationship is inferred from this borrowed view.
struct __attribute__((may_alias)) ReputationCounter {
    unsigned char unknown_00[0x38];
    int value;
    int remainingUpdates;
    void* text;
    void* marker;
    void* selection;

    static void NFS_THISCALL Update(ReputationCounter* counter, void* unread);
};

static_assert(offsetof(ReputationCounter, value) == 0x38);
static_assert(offsetof(ReputationCounter, remainingUpdates) == 0x3c);
static_assert(offsetof(ReputationCounter, text) == 0x40);
static_assert(offsetof(ReputationCounter, marker) == 0x44);
static_assert(offsetof(ReputationCounter, selection) == 0x48);

}  // namespace nfs::frontend
