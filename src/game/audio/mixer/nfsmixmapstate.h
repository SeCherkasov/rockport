#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

struct NFSMixMap;

// NFSMixMapState, as its methods read it. Offsets are from the bodies at
// 0x004E33B0, 0x004E3520, 0x004E3940, 0x004E3AB0, 0x004E3BE0; the size is
// not known (no allocation site read). The word at +0x40 is read as int and
// as unsigned and stays At<> in the bodies.
struct NFSMixMapState {
    static NFSMixMap* NFS_THISCALL ResolveRequestMap(
        NFSMixMapState* self, unsigned request);
    static void NFS_THISCALL ConfigureRecordBindings(
        NFSMixMapState* self, void* first, void* second, void* third, int count);
    static void NFS_THISCALL ClearRecordBindings(NFSMixMapState* self);
    static void NFS_THISCALL CreateNoteMixVoices(NFSMixMapState* self);
    static void NFS_THISCALL CreateRecordMixStates(NFSMixMapState* self);
    static void NFS_THISCALL CreateSpatialMixControls(NFSMixMapState* self);
    static void NFS_THISCALL CreateSubMixChannels(NFSMixMapState* self);
    static void NFS_THISCALL CreateMasterMixChannels(NFSMixMapState* self);
    static void NFS_THISCALL InitializeSubChannels(NFSMixMapState* self);
    static void NFS_THISCALL InitializeMasterChannels(NFSMixMapState* self);

    unsigned char pad_0[0x4];
    void* field_4;
    unsigned char pad_8[0x4];
    unsigned char* field_c;
    unsigned char* field_10;
    unsigned char* field_14;
    unsigned char pad_18[0x4];
    unsigned char* field_1c;
    unsigned char pad_20[0x4];
    unsigned char* field_24;
    unsigned char pad_28[0x4];
    void* field_2c;
    unsigned char* field_30;
    unsigned char* field_34;
    int field_38;
    unsigned char pad_3c[0x10];
    int field_4c;
    unsigned char pad_50[0x4];
    int field_54;
    int field_58;
    void* field_5c;
};

static_assert(offsetof(NFSMixMapState, field_4) == 0x4);
static_assert(offsetof(NFSMixMapState, field_c) == 0xc);
static_assert(offsetof(NFSMixMapState, field_10) == 0x10);
static_assert(offsetof(NFSMixMapState, field_14) == 0x14);
static_assert(offsetof(NFSMixMapState, field_1c) == 0x1c);
static_assert(offsetof(NFSMixMapState, field_24) == 0x24);
static_assert(offsetof(NFSMixMapState, field_2c) == 0x2c);
static_assert(offsetof(NFSMixMapState, field_30) == 0x30);
static_assert(offsetof(NFSMixMapState, field_34) == 0x34);
static_assert(offsetof(NFSMixMapState, field_38) == 0x38);
static_assert(offsetof(NFSMixMapState, field_4c) == 0x4c);
static_assert(offsetof(NFSMixMapState, field_54) == 0x54);
static_assert(offsetof(NFSMixMapState, field_58) == 0x58);
static_assert(offsetof(NFSMixMapState, field_5c) == 0x5c);

}  // namespace nfs::audio
