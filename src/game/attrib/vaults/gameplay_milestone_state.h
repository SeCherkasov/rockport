#pragma once

#include <cstddef>

namespace nfs::attrib {

// The profile stores the tracking payload, excluding the map's separate key.
// The two values stay encoded so copying does not consume floating-point data.
struct __attribute__((may_alias)) SavedMilestoneState {
    unsigned collectionKey;
    unsigned valueBits;
    unsigned secondaryValueBits;
    unsigned flags;
};

static_assert(sizeof(SavedMilestoneState) == 0x10);
static_assert(offsetof(SavedMilestoneState, collectionKey) == 0);
static_assert(offsetof(SavedMilestoneState, valueBits) == 4);
static_assert(offsetof(SavedMilestoneState, secondaryValueBits) == 8);
static_assert(offsetof(SavedMilestoneState, flags) == 0xc);

}  // namespace nfs::attrib
