#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

// NFSMixMaster, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
struct NFSMixMaster {
    static void NFS_THISCALL CreateMainMap(NFSMixMaster* self, int slot);
    static void CreateMainMapIncoming(NFSMixMaster* self, volatile unsigned* incoming);

    static void NFS_THISCALL DestroyMainMap(NFSMixMaster* self);
    static void NFS_THISCALL EmptyMainMap(NFSMixMaster* self);

    unsigned char pad_0[0x4];
    unsigned field_4;
    unsigned char pad_8[0x18];
    void* field_20;
    unsigned char pad_24[0x4];
    void* field_28;
    unsigned char pad_2c[0x8];
    unsigned char field_34;
};
static_assert(offsetof(NFSMixMaster, field_4) == 0x4);
static_assert(offsetof(NFSMixMaster, field_20) == 0x20);
static_assert(offsetof(NFSMixMaster, field_28) == 0x28);
static_assert(offsetof(NFSMixMaster, field_34) == 0x34);

}  // namespace nfs::audio
