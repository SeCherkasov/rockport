#pragma once

#include <cstddef>

namespace nfs::attrib {

// The manager's open-addressed table stores a shifted key and an opaque word.
// Different callers interpret the word; lookup does not impose a pointer type.
struct __attribute__((may_alias)) GameplayLookupSlot {
    unsigned key;
    unsigned value;
};
static_assert(sizeof(GameplayLookupSlot) == 8);
static_assert(offsetof(GameplayLookupSlot, value) == 4);

}  // namespace nfs::attrib
