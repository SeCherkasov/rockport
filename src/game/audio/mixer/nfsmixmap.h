#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

// NFSMixMap, as its methods read it. Offsets and types are from the bodies
// at 0x004E24B0, 0x004E90A0, 0x004E9420, 0x004E9780, 0x004E9960,
// 0x004F16F0, 0x004F4270; the size is not proven, so it is not asserted.
// Further offsets are from the bodies at 0x004E1F80, 0x004E30D0, 0x004E9AB0,
// 0x004F17F0.
struct NFSMixMap {
    static NFSMixMap* NFS_THISCALL FindTerminalMap(NFSMixMap* self);
    static NFSMixMap* NFS_THISCALL SelectChildMap(NFSMixMap* self);
    static unsigned NFS_THISCALL ReadDescriptionSlotWord(NFSMixMap* self, int index);
    static unsigned NFS_THISCALL WriteDescriptionSlotWord(
        NFSMixMap* self, int index, unsigned word);
    static void* NFS_THISCALL InternInputRecord(
        NFSMixMap* self, const volatile unsigned* key);
    static void* NFS_THISCALL EmitNoteInputWords(
        NFSMixMap* self, void* description, unsigned tag);
    static void* NFS_THISCALL EmitRecordInputWords(
        NFSMixMap* self, void* description, unsigned tag);
    static void* NFS_THISCALL BindInputRecords(
        NFSMixMap* self, void** out, const unsigned* source,
        unsigned search, unsigned extra);
    static void* NFS_THISCALL AcquireClearedRecord64(NFSMixMap* self, unsigned char bump);
    static void* NFS_THISCALL AcquireWordSlot(NFSMixMap* self, unsigned char bump);
    static void* NFS_THISCALL AcquireSeededRecord32(NFSMixMap* self, unsigned char bump);
    static void* NFS_THISCALL AcquireControlRecord12(NFSMixMap* self, unsigned char bump);
    static void* NFS_THISCALL AcquireStateRecord96(NFSMixMap* self, unsigned char bump);
    static void* NFS_THISCALL ReserveWorkWords(NFSMixMap* self, unsigned count);
    static void NFS_THISCALL AccumulateBoundedInputs(NFSMixMap* self);
    static void NFS_THISCALL AccumulateEnabledInputs(NFSMixMap* self);
    static void NFS_THISCALL CreateStateChannels(NFSMixMap* self, int index, int count);
    static void NFS_THISCALL AllocateDistinctInputs(NFSMixMap* self);
    static void NFS_THISCALL ResolveWorkingInputs(NFSMixMap* self);
    static void NFS_THISCALL RefreshVoiceReferences(NFSMixMap* self);
    static void NFS_THISCALL CountWorkingBuffers(NFSMixMap* self);
    static void NFS_THISCALL AllocateWorkingBuffers(NFSMixMap* self);
    static void NFS_THISCALL InitializeStateChannels(NFSMixMap* self);
    static void NFS_THISCALL CreateMainMapState(NFSMixMap* self, int index, int count, int slot);

    static NFSMixMap* NFS_THISCALL Construct(NFSMixMap* self);
    static void NFS_THISCALL Initialize(NFSMixMap* self, int* map, void* owner);
    static void NFS_THISCALL ReleaseMainBuffers(NFSMixMap* self);

    unsigned field_0;
    int field_4;
    unsigned char pad_8[0x30];
    void* field_38;
    int field_3c;
    unsigned field_40;
    unsigned field_44;
    unsigned char pad_48[0x4];
    float field_4c;
    void* field_50;
    unsigned char pad_54[0x8];
    void** field_5c;
    unsigned field_60;
    int field_64;
    unsigned field_68;
    unsigned char pad_6c[0x4];
    int field_70;
    unsigned char pad_74[0x8];
    int field_7c;
    int field_80;
    unsigned char pad_84[0x54];
    int field_d8;
    int field_dc;
    int field_e0;
    int field_e4;
    unsigned char pad_e8[0x40];
    unsigned char* field_128;
    unsigned* field_12c;
    unsigned char pad_130[0xc];
    void* field_13c;
    unsigned char* field_140;
    unsigned char pad_144[0x8];
    unsigned char* field_14c;
    unsigned char pad_150[0x10];
    unsigned char** field_160;
    unsigned char pad_164[0x14];
    int field_178;
    int field_17c;
    int field_180;
    int field_184;
    int field_188;
    int field_18c;
    int field_190;
    int field_194;
    unsigned char pad_198[0x4];
    int field_19c;
    unsigned char pad_1a0[0x4];
    int field_1a4;
    unsigned char pad_1a8[0x8];
    unsigned* field_1b0;
    unsigned* field_1b4;
    unsigned field_1b8;
    unsigned char pad_1bc[0x1c];
    unsigned field_1d8;
    unsigned field_1dc;
};

static_assert(offsetof(NFSMixMap, field_0) == 0x0);
static_assert(offsetof(NFSMixMap, field_4) == 0x4);
static_assert(offsetof(NFSMixMap, field_38) == 0x38);
static_assert(offsetof(NFSMixMap, field_3c) == 0x3c);
static_assert(offsetof(NFSMixMap, field_40) == 0x40);
static_assert(offsetof(NFSMixMap, field_44) == 0x44);
static_assert(offsetof(NFSMixMap, field_4c) == 0x4c);
static_assert(offsetof(NFSMixMap, field_50) == 0x50);
static_assert(offsetof(NFSMixMap, field_5c) == 0x5c);
static_assert(offsetof(NFSMixMap, field_60) == 0x60);
static_assert(offsetof(NFSMixMap, field_64) == 0x64);
static_assert(offsetof(NFSMixMap, field_68) == 0x68);
static_assert(offsetof(NFSMixMap, field_70) == 0x70);
static_assert(offsetof(NFSMixMap, field_7c) == 0x7c);
static_assert(offsetof(NFSMixMap, field_80) == 0x80);
static_assert(offsetof(NFSMixMap, field_d8) == 0xd8);
static_assert(offsetof(NFSMixMap, field_dc) == 0xdc);
static_assert(offsetof(NFSMixMap, field_e0) == 0xe0);
static_assert(offsetof(NFSMixMap, field_e4) == 0xe4);
static_assert(offsetof(NFSMixMap, field_128) == 0x128);
static_assert(offsetof(NFSMixMap, field_12c) == 0x12c);
static_assert(offsetof(NFSMixMap, field_13c) == 0x13c);
static_assert(offsetof(NFSMixMap, field_140) == 0x140);
static_assert(offsetof(NFSMixMap, field_14c) == 0x14c);
static_assert(offsetof(NFSMixMap, field_160) == 0x160);
static_assert(offsetof(NFSMixMap, field_178) == 0x178);
static_assert(offsetof(NFSMixMap, field_17c) == 0x17c);
static_assert(offsetof(NFSMixMap, field_180) == 0x180);
static_assert(offsetof(NFSMixMap, field_184) == 0x184);
static_assert(offsetof(NFSMixMap, field_188) == 0x188);
static_assert(offsetof(NFSMixMap, field_18c) == 0x18c);
static_assert(offsetof(NFSMixMap, field_190) == 0x190);
static_assert(offsetof(NFSMixMap, field_194) == 0x194);
static_assert(offsetof(NFSMixMap, field_19c) == 0x19c);
static_assert(offsetof(NFSMixMap, field_1a4) == 0x1a4);
static_assert(offsetof(NFSMixMap, field_1b0) == 0x1b0);
static_assert(offsetof(NFSMixMap, field_1b4) == 0x1b4);
static_assert(offsetof(NFSMixMap, field_1b8) == 0x1b8);
static_assert(offsetof(NFSMixMap, field_1d8) == 0x1d8);
static_assert(offsetof(NFSMixMap, field_1dc) == 0x1dc);

}  // namespace nfs::audio
