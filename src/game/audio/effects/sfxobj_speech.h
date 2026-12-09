#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::audio {
// Observed SFXObj_Speech cells; allocation 0x50, constructor 0x004F64A0.
struct SFXObj_Speech {
    unsigned vtable;
    unsigned char base[0x24];
    void* source;
    unsigned unknown_2c;
    unsigned position[3];
    unsigned unknown_3c;
    unsigned char followsZone;
    unsigned char unknown_41[3];
    void* zone;
    unsigned unknown_48[2];

    static void* NFS_THISCALL Construct(void*);
    static void NFS_THISCALL Destroy(void*);
    static unsigned NFS_THISCALL Register(SFXObj_Speech*);
    static int NFS_THISCALL SelectSlot(SFXObj_Speech*, void*);
    static void* NFS_THISCALL AttachSource(SFXObj_Speech*, void*);
    static unsigned NFS_THISCALL Update(SFXObj_Speech*, unsigned);
};
static_assert(offsetof(SFXObj_Speech, source) == 0x28);
static_assert(offsetof(SFXObj_Speech, position) == 0x30);
static_assert(offsetof(SFXObj_Speech, followsZone) == 0x40);
static_assert(offsetof(SFXObj_Speech, zone) == 0x44);
static_assert(sizeof(SFXObj_Speech) == 0x50);
} // namespace nfs::audio
