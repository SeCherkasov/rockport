#pragma once

#include <cstddef>

namespace nfs::attrib {

// Only the two-word prefix is fixed; payload follows in the same allocation.
struct __attribute__((may_alias)) GameplayHeapBlock {
    unsigned rawKey;
    unsigned payloadBytes;

    unsigned StorageBytes() const {
        return (payloadBytes + 0x17u) & ~15u;
    }
};
static_assert(sizeof(GameplayHeapBlock) == 8);
static_assert(offsetof(GameplayHeapBlock, payloadBytes) == 4);

}  // namespace nfs::attrib
