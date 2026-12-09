#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

// SoundCop owns the 0xA0-byte sound component created at 6B49A0/6B4AA0.
// Its siren/horn sources are borrowed behavior bindings; destruction delegates
// to SoundCar before the deleting entry optionally frees this allocation.
struct SoundCop {
    static void* NFS_THISCALL ConstructEntry(void*, void* parameters);
    static void* CreateEntry(void* parameters);
    void OnBehaviorChanged(const void* message);
    void OnService(void* output);
    static void NFS_THISCALL BehaviorChangedEntry(void*, const void* message);
    static void NFS_THISCALL ServiceEntry(void*, void* output);
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned flags);
    static void* NFS_THISCALL DeletePrimaryEntry(void*, unsigned flags);
    static void* NFS_THISCALL DeleteListenerEntry(void*, unsigned flags);
    static void* NFS_THISCALL DeleteTaskListenerEntry(void*, unsigned flags);

private:
    static void* CreateIncoming(const volatile unsigned* originalWord);
    static void* DeleteIncoming(SoundCop*, const volatile unsigned char* originalFlags);

public:
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x28];
    union {
        void* field_34;
        void* volatile behaviorOwner;
    };
    unsigned char pad_38[0x14];
    unsigned field_4c;
    unsigned char pad_50[0x4];
    unsigned field_54;
    unsigned char pad_58[0x40];
    union {
        void* field_98;
        void* volatile sirenSource;
    };
    union {
        void* field_9c;
        void* volatile hornSource;
    };
};

static_assert(offsetof(SoundCop, field_0) == 0x0);
static_assert(offsetof(SoundCop, field_8) == 0x8);
static_assert(offsetof(SoundCop, field_34) == 0x34);
static_assert(offsetof(SoundCop, field_4c) == 0x4c);
static_assert(offsetof(SoundCop, field_54) == 0x54);
static_assert(offsetof(SoundCop, field_98) == 0x98);
static_assert(offsetof(SoundCop, field_9c) == 0x9c);

static_assert(offsetof(SoundCop, behaviorOwner) == 0x34);
static_assert(offsetof(SoundCop, sirenSource) == 0x98);
static_assert(offsetof(SoundCop, hornSource) == 0x9c);
static_assert(sizeof(SoundCop) == 0xa0);

}  // namespace nfs::audio
