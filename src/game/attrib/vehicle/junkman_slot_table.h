#pragma once

#include <cstddef>
#include <cstdint>

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::attrib {

struct JunkmanSlotRow {
    std::uint32_t slot;
    const void* name;
    std::uint32_t presenceKey;
    std::uint32_t ceilingKey;
    std::uint32_t levelKey;
    std::uint32_t partKey;
    std::uint32_t transferKey;
};

// The comparison map splits row zero after its name. Keep the prefix and
// residue to preserve both labels and let all eight rows share one owner.
struct JunkmanSlotStorage {
    float pedalThreshold;
    std::uint32_t unk_04[12];
    JunkmanSlotRow rows[8];  // Seven slots and the zero-presence terminator.
    std::uint32_t unk_114[4];
};

static_assert(sizeof(JunkmanSlotRow) == 0x1c);
static_assert(offsetof(JunkmanSlotRow, name) == 0x04);
static_assert(offsetof(JunkmanSlotRow, presenceKey) == 0x08);
static_assert(offsetof(JunkmanSlotRow, ceilingKey) == 0x0c);
static_assert(offsetof(JunkmanSlotRow, levelKey) == 0x10);
static_assert(offsetof(JunkmanSlotRow, partKey) == 0x14);
static_assert(offsetof(JunkmanSlotRow, transferKey) == 0x18);
static_assert(offsetof(JunkmanSlotStorage, rows) == 0x34);
static_assert(offsetof(JunkmanSlotStorage, rows[0].presenceKey) == 0x3c);
static_assert(offsetof(JunkmanSlotStorage, rows[7].presenceKey) == 0x100);
static_assert(offsetof(JunkmanSlotStorage, unk_114) == 0x114);
static_assert(alignof(JunkmanSlotStorage) == 4);
static_assert(sizeof(JunkmanSlotStorage) == 0x124);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern JunkmanSlotStorage junkmanSlotStorage __asm__("junkman_slot_storage");
#endif

// Existing walkers retain their access width, load order and sentinel tests.
inline unsigned JunkmanSlotTableAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(junkmanSlotStorage.rows);
#else
    return NFS_AT(data_008F876C, 0x34);
#endif
}

inline unsigned JunkmanFirstPresenceAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(&junkmanSlotStorage.rows[0].presenceKey);
#else
    return NFS_AT(data_008F87A8);
#endif
}

}  // namespace nfs::attrib
