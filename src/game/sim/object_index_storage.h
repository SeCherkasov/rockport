#pragma once

#include "game/sim/interface_index.h"

namespace nfs::sim {

struct ObjectIndexSlot {
    InterfaceIndex index;
    unsigned char unk_10[0x50];
};

static_assert(sizeof(ObjectIndexSlot) == 0x60);

struct ObjectIndexStorage {
    static constexpr unsigned kSlots = 10;

    static constexpr unsigned SlotOffset(unsigned slot) {
        return slot * sizeof(ObjectIndexSlot);
    }
    static constexpr unsigned WordsOffset(unsigned slot) {
        return SlotOffset(slot) + offsetof(InterfaceIndex, words);
    }
    static constexpr unsigned CapacityOffset(unsigned slot) {
        return SlotOffset(slot) + offsetof(InterfaceIndex, capacity);
    }
    static constexpr unsigned CountOffset(unsigned slot) {
        return SlotOffset(slot) + offsetof(InterfaceIndex, count);
    }

    static constexpr auto Immediate() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return slots_;
#else
        return 0x0092cd18u;
#endif
    }
    [[gnu::always_inline]] static inline unsigned Address(unsigned offset = 0u) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return reinterpret_cast<unsigned>(Immediate()) + offset;
#else
        return Immediate() + offset;
#endif
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static ObjectIndexSlot slots_[kSlots] __asm__("nfs_sim_object_indices");
#endif
};

}  // namespace nfs::sim
