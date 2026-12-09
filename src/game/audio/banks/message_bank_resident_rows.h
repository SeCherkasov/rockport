#pragma once

#include "core/opaque.h"
#include <cstddef>

namespace nfs::audio::message_bank_rows {

// The bank lifecycle and the channel queue share these sixteen rows.
struct __attribute__((may_alias)) ResidentRow {
    volatile unsigned stamp;
    volatile unsigned short tag;
    volatile unsigned char occupied;
    volatile unsigned char channel;
    void* volatile record;
    void* volatile message;
};
static_assert(sizeof(ResidentRow) == 16);
static_assert(offsetof(ResidentRow, tag) == 4);
static_assert(offsetof(ResidentRow, occupied) == 6);
static_assert(offsetof(ResidentRow, channel) == 7);
static_assert(offsetof(ResidentRow, record) == 8);
static_assert(offsetof(ResidentRow, message) == 12);
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);

inline constexpr unsigned kResidentRowCount = 16;
using ResidentTable = ResidentRow[kResidentRowCount];
static_assert(sizeof(ResidentTable) == 0x100);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern ResidentTable residentRows;
#endif

inline ResidentTable& Residents() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return residentRows;
#else
    return *reinterpret_cast<ResidentTable*>(0x009C2AE0u);
#endif
}

inline ResidentRow& RowAt(unsigned index) {
    // Preserve the original unsigned address calculation at raw slot entries.
    const unsigned base = ::nfs::Opaque(reinterpret_cast<unsigned>(&Residents()));
    const unsigned address = base + index * static_cast<unsigned>(sizeof(ResidentRow));
    return *reinterpret_cast<ResidentRow*>(address);
}

} // namespace nfs::audio::message_bank_rows
