#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

// NIS playback object. Only the witnessed fields are described here.
struct SFXObj_NISStream {
    unsigned char pad_0[0xc];
    void* field_c;
    void* field_10;
    unsigned char pad_14[0x14];
    unsigned char field_28;
    unsigned char field_29;
    unsigned char pad_2a[0x2];
    void* field_2c;
    int field_30;

    static unsigned NFS_THISCALL Initialize(SFXObj_NISStream* self);
    static void* NFS_THISCALL FinishRequest(SFXObj_NISStream* self);
    static void* NFS_THISCALL ClearAttachedProgress(SFXObj_NISStream* self);
    static int StopPlayback();
    static unsigned BeginPlayback();
    static unsigned NFS_STDCALL PrepareChannel(unsigned char active);
    static unsigned NFS_THISCALL RequestPlayback(SFXObj_NISStream* self,
        unsigned key, unsigned choice, unsigned selector, unsigned keepReport);
    static unsigned NFS_THISCALL RequestWithProgress(SFXObj_NISStream* self,
        unsigned key, unsigned choice, unsigned report, unsigned selector);
    static unsigned NFS_THISCALL UpdateProgress(SFXObj_NISStream* self, unsigned unused);
};
static_assert(offsetof(SFXObj_NISStream, field_c) == 0xc);
static_assert(offsetof(SFXObj_NISStream, field_10) == 0x10);
static_assert(offsetof(SFXObj_NISStream, field_28) == 0x28);
static_assert(offsetof(SFXObj_NISStream, field_29) == 0x29);
static_assert(offsetof(SFXObj_NISStream, field_2c) == 0x2c);
static_assert(offsetof(SFXObj_NISStream, field_30) == 0x30);

}  // namespace nfs::audio
