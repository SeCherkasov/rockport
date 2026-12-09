#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::audio {
// SFXObj_Woosh, allocation/constructor 004F81E0/004F6320.
struct SFXObj_Woosh {
    unsigned vtable;
    unsigned char base[0x24];
    unsigned stitch;
    unsigned playback[4];
    unsigned unknown_3c;
    unsigned unknown_40;
    void* wrapper;
    void* source;
    void* controller;

    static void* NFS_THISCALL Construct(void*);
    static void NFS_THISCALL Destroy(void*);
    static unsigned NFS_THISCALL Start(SFXObj_Woosh*);
    static unsigned NFS_THISCALL Update(SFXObj_Woosh*, unsigned);
};
static_assert(sizeof(SFXObj_Woosh) == 0x50);
static_assert(offsetof(SFXObj_Woosh, stitch) == 0x28);
static_assert(offsetof(SFXObj_Woosh, playback) == 0x2c);
static_assert(offsetof(SFXObj_Woosh, wrapper) == 0x44);
static_assert(offsetof(SFXObj_Woosh, source) == 0x48);
static_assert(offsetof(SFXObj_Woosh, controller) == 0x4c);
} // namespace nfs::audio
