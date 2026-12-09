#pragma once

#include <cstddef>

namespace nfs::file {

// Shared with the runtime's descriptor banks. The native section and the two
// unknown bytes retain their existing storage and lifetime.
struct Descriptor {
    int nativeHandle;
    // open01, eof02, newline04, pipe08, no-inherit10, append20,
    // device40, text80. Keep the byte and its callers' signed promotions.
    unsigned char flags;
    char lookAhead;
    unsigned char unk_06[2];
    unsigned lockInitialized;
    unsigned char criticalSection[0x18];
};

static_assert(sizeof(Descriptor) == 0x24);
static_assert(alignof(Descriptor) == 4);
static_assert(offsetof(Descriptor, nativeHandle) == 0);
static_assert(offsetof(Descriptor, flags) == 4);
static_assert(offsetof(Descriptor, lookAhead) == 5);
static_assert(offsetof(Descriptor, lockInitialized) == 8);
static_assert(offsetof(Descriptor, criticalSection) == 0xc);

}  // namespace nfs::file
