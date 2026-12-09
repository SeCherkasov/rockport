#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {
struct MemoryCard;

struct MemoryCardPublication {
    MemoryCard* current;
    unsigned char unk_04[4];
};
static_assert(sizeof(MemoryCardPublication) == 8);
static_assert(offsetof(MemoryCardPublication, current) == 0);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern MemoryCardPublication memoryCardPublication __asm__("memoryCardPublication");
#endif

[[gnu::always_inline]] inline MemoryCard*& PublishedMemoryCard() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return memoryCardPublication.current;
#else
    return *reinterpret_cast<MemoryCard**>(NFS_DATA(0x0091cb20u));
#endif
}

[[gnu::always_inline]] inline MemoryCard* ReadPublishedMemoryCard() {
    MemoryCard* const volatile& slot = PublishedMemoryCard();
    return slot;
}
}  // namespace nfs::frontend
