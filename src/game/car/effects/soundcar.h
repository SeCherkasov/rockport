#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// SoundCar, as its methods read it. Offsets are from the bodies at
// 0x00694160, 0x006A3F60, 0x006A4040, 0x006B45C0; `this` is the object
// itself in each. Delete6B0600 and the handle at +0x84 prove the 0x98 extent.
struct SoundCar {
    static void* NFS_THISCALL ConstructEntry(void*, void* source, void* extra);
    void OnBehaviorChanged(const void* message);
    static void NFS_THISCALL BehaviorChangedEntry(void*, const void* message);
    static void NFS_THISCALL ServiceEntry(void*, void* output);
    void Destroy();
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned);

    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x21];
    unsigned char field_2d;
    unsigned char pad_2e[0x6];
    union {
        void* field_34;
        void* volatile behaviorOwner;
    };
    unsigned char pad_38[0x10];
    union {
        void* field_48;
        void* volatile sourceOwner;
    };
    unsigned field_4c;
    void* field_50;
    unsigned field_54;
    void* field_58;
    unsigned char pad_5c[0x4];
    union {
        void* field_60;
        void* volatile rangeSource;
    };
    union {
        void* field_64;
        void* volatile controlSource;
    };
    union {
        void* field_68;
        void* volatile transmissionSource;
    };
    union {
        void* field_6c;
        void* volatile entrySource;
    };
    union {
        void* field_70;
        void* volatile stateSource;
    };
    union {
        void* field_74;
        void* volatile stateGate;
    };
    union {
        void* field_78;
        void* volatile meterSource;
    };
    union {
        void* field_7c;
        float volatile mappedRange;
    };
    union {
        void* field_80;
        unsigned volatile stateOverride;
    };
    unsigned char pad_84[0x8];
    union {
        void* field_8c;
        void* volatile mappingProfile;
    };
    unsigned char unk_90[8];

private:
    static void* ConstructIncoming(SoundCar*, volatile unsigned* originalWords);
    static void ServiceIncoming(SoundCar*, volatile unsigned* originalWord);
    static void* DeleteIncoming(SoundCar*, const volatile unsigned char* originalFlags);
};
static_assert(offsetof(SoundCar, field_0) == 0x0);
static_assert(offsetof(SoundCar, field_8) == 0x8);
static_assert(offsetof(SoundCar, field_2d) == 0x2d);
static_assert(offsetof(SoundCar, field_34) == 0x34);
static_assert(offsetof(SoundCar, field_48) == 0x48);
static_assert(offsetof(SoundCar, field_4c) == 0x4c);
static_assert(offsetof(SoundCar, field_50) == 0x50);
static_assert(offsetof(SoundCar, field_54) == 0x54);
static_assert(offsetof(SoundCar, field_58) == 0x58);
static_assert(offsetof(SoundCar, field_60) == 0x60);
static_assert(offsetof(SoundCar, field_64) == 0x64);
static_assert(offsetof(SoundCar, field_68) == 0x68);
static_assert(offsetof(SoundCar, field_6c) == 0x6c);
static_assert(offsetof(SoundCar, field_70) == 0x70);
static_assert(offsetof(SoundCar, field_74) == 0x74);
static_assert(offsetof(SoundCar, field_78) == 0x78);
static_assert(offsetof(SoundCar, field_7c) == 0x7c);
static_assert(offsetof(SoundCar, field_80) == 0x80);
static_assert(offsetof(SoundCar, field_8c) == 0x8c);

static_assert(offsetof(SoundCar, behaviorOwner) == 0x34);
static_assert(offsetof(SoundCar, sourceOwner) == 0x48);
static_assert(offsetof(SoundCar, rangeSource) == 0x60);
static_assert(offsetof(SoundCar, controlSource) == 0x64);
static_assert(offsetof(SoundCar, transmissionSource) == 0x68);
static_assert(offsetof(SoundCar, entrySource) == 0x6c);
static_assert(offsetof(SoundCar, stateSource) == 0x70);
static_assert(offsetof(SoundCar, stateGate) == 0x74);
static_assert(offsetof(SoundCar, meterSource) == 0x78);
static_assert(offsetof(SoundCar, mappedRange) == 0x7c);
static_assert(offsetof(SoundCar, stateOverride) == 0x80);
static_assert(offsetof(SoundCar, mappingProfile) == 0x8c);
static_assert(sizeof(SoundCar) == 0x98);

}  // namespace nfs::car
