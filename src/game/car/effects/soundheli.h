#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// SoundHeli, as its methods read it. Offsets are from the bodies at
// 0x006A49C0; Delete6B0A20 proves the complete 0x60 extent.
// Further offsets are from the body at 0x00694980.
struct SoundHeli {
    static void* NFS_THISCALL ConstructEntry(void*, void*);
    static void* CreateEntry(void*);
    void Destroy();
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned);
    static unsigned NFS_THISCALL MatchesServiceEntry(const volatile SoundHeli*, unsigned, unsigned);

    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x21];
    unsigned char field_2d;
    unsigned char pad_2e[0x6];
    void* field_34;
    unsigned char pad_38[0x14];
    unsigned field_4c;
    unsigned char pad_50[0x4];
    void* field_54;
    unsigned char pad_58[0x4];
    void* field_5c;

private:
    static void* ConstructIncoming(SoundHeli*, volatile unsigned* originalWord);
    static void* CreateIncoming(const volatile unsigned* originalWord);
    static void* DeleteIncoming(SoundHeli*, const volatile unsigned char* originalFlags);
};

static_assert(offsetof(SoundHeli, field_0) == 0x0);
static_assert(offsetof(SoundHeli, field_8) == 0x8);
static_assert(offsetof(SoundHeli, field_2d) == 0x2d);
static_assert(offsetof(SoundHeli, field_34) == 0x34);
static_assert(offsetof(SoundHeli, field_4c) == 0x4c);
static_assert(offsetof(SoundHeli, field_54) == 0x54);
static_assert(offsetof(SoundHeli, field_5c) == 0x5c);

static_assert(sizeof(SoundHeli) == 0x60);

}  // namespace nfs::car
