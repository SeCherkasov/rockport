#pragma once

#include "core/opaque.h"

#include <cstddef>

namespace nfs::audio {
struct ChannelSelectionEntry;
namespace channel_state {
// A working channel owns its published rows and the borrowed selection state.
struct __attribute__((may_alias)) ChannelRow {
    volatile unsigned value;
    volatile unsigned short tableIndex;
    volatile unsigned short bound;
    volatile unsigned short pick;
    unsigned char unk_0a[2];
};
struct __attribute__((may_alias)) ChannelStorage {
    ChannelSelectionEntry* volatile descriptor;
    void* volatile shape;
    volatile unsigned char selected;
    volatile unsigned char active;
    volatile unsigned char rowCount;
    volatile unsigned char unk_0b;
    unsigned* volatile indices;
    ChannelRow rows[12];
};
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);
static_assert(sizeof(ChannelRow) == 12);
static_assert(offsetof(ChannelRow, tableIndex) == 4);
static_assert(offsetof(ChannelRow, bound) == 6);
static_assert(offsetof(ChannelRow, pick) == 8);
static_assert(sizeof(ChannelStorage) == 160);
static_assert(offsetof(ChannelStorage, descriptor) == 0);
static_assert(offsetof(ChannelStorage, shape) == 4);
static_assert(offsetof(ChannelStorage, selected) == 8);
static_assert(offsetof(ChannelStorage, active) == 9);
static_assert(offsetof(ChannelStorage, rowCount) == 10);
static_assert(offsetof(ChannelStorage, unk_0b) == 11);
static_assert(offsetof(ChannelStorage, indices) == 12);
static_assert(offsetof(ChannelStorage, rows) == 16);

inline constexpr unsigned kChannelCount = 8;
using ChannelTable = ChannelStorage[kChannelCount];
static_assert(sizeof(ChannelTable) == 0x500);
static_assert(alignof(ChannelTable) == 4);

// Speech registration publishes routes 0 and 2. The six-bit shape count
// can carry a row walk into later records, all within this same array.
static_assert(2u * sizeof(ChannelStorage) + offsetof(ChannelStorage, rows) +
                  (0xffu >> 2) * sizeof(ChannelRow) <= sizeof(ChannelTable));

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern ChannelTable messageBankChannels;
#endif

inline ChannelTable& Channels() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return messageBankChannels;
#else
    return *reinterpret_cast<ChannelTable*>(0x009c2c28u);
#endif
}

inline ChannelStorage* ChannelAt(unsigned channel) {
    // Keep native address arithmetic for the raw entries. Retirement
    // callers admit only indices in the eight-record channel table.
    const unsigned base = ::nfs::Opaque(reinterpret_cast<unsigned>(&Channels()));
    return reinterpret_cast<ChannelStorage*>(base + channel * sizeof(ChannelStorage));
}

inline ChannelRow* PublishedRow(unsigned channel, unsigned index) {
    const unsigned address = reinterpret_cast<unsigned>(ChannelAt(channel));
    return reinterpret_cast<ChannelRow*>(
        address + offsetof(ChannelStorage, rows) + index * sizeof(ChannelRow));
}

} // namespace channel_state
} // namespace nfs::audio
