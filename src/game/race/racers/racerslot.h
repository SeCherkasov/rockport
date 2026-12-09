#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {

unsigned NFS_THISCALL RacerSlotWordAt_735ad0(void* self, unsigned index);

// The manager's four pointer slots occupy +0x08..+0x17. 0x00755140 and
// 0x00761B30 walk exactly these four entries; +0x18 is a separate flag byte.
constexpr unsigned kRacerSlotCount = 4;
static_assert(sizeof(::nfs::copy::Bss_009B0FA0::field_08) == kRacerSlotCount * 4);

inline void* RacerSlotAtIndex(void* self, unsigned index) {
    // Validate the original index before multiplication, so e.g. 0x40000000
    // cannot wrap into the first slot on 32-bit x86.
    if (index >= kRacerSlotCount) {
        return nullptr;
    }
    auto* const owner = static_cast<::nfs::copy::Bss_009B0FA0*>(self);
    void* slot;
    __builtin_memcpy(&slot, &owner->field_08[index], sizeof slot);
    return slot;
}

inline void* RacerSlotAtByteOffset(void* self, ::nfs::Address byteOffset) {
    if ((byteOffset & 3u) != 0 || byteOffset > 12u) {
        return nullptr;
    }
    return RacerSlotAtIndex(self, byteOffset / 4u);
}

}  // namespace nfs::race
