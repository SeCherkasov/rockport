#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"

namespace nfs::audio {
struct VehicleSoundState;

// The base vehicle sound source. Derived TunerCar storage starts after 0x120.
struct __attribute__((may_alias)) EaxCar {
    void* vtable;
    unsigned unk_04;
    unsigned unk_08;
    void* controlFactory;
    void* factoryOwner;
    unsigned unk_14;
    unsigned char unk_18[4];
    VehicleSoundState* activeRecord;
    void* links;
    void* controls;
    unsigned controlMask;
    unsigned controlCount;
    unsigned remapState;
    VehicleSoundState* record;
    unsigned char attached;
    unsigned char unk_39[3];
    unsigned unk_3c;
    unsigned unk_40;
    unsigned unk_44;
    attrib::CollectionHandle attributes;
    unsigned unk_5c;
    unsigned char unk_60[0x14];
    unsigned unk_74;
    unsigned unk_78;
    unsigned unk_7c;
    unsigned char unk_80;
    unsigned char unk_81[0x27];
    unsigned controlKind;
    unsigned unk_ac;
    unsigned kind;
    unsigned unk_b4;
    unsigned unk_b8;
    unsigned unk_bc;
    unsigned unk_c0;
    unsigned unk_c4;
    unsigned unk_c8;
    unsigned unk_cc;
    attrib::CollectionHandle engineAudio;
    attrib::CollectionHandle sampleSelection;
    attrib::CollectionHandle turboAudio;
    attrib::CollectionHandle engineReference;

    EaxCar* Initialize();
    void Destroy();
    EaxCar* Delete(unsigned flags);
    static EaxCar* Create();
    void Attach(VehicleSoundState* source);
    void Reset(unsigned mask);
    void Update(void* stepWord);
    void UpdateControls();
    static unsigned NFS_THISCALL Detach(EaxCar*) __attribute__((naked, noipa));
    static int HandleMessage(int message, unsigned first, unsigned second);
    static unsigned NFS_THISCALL Kind(const EaxCar* source);
    static void NFS_THISCALL ResetUnkC8(EaxCar* source);
    static int NFS_THISCALL InitializeLimit(EaxCar* source);
    long double VelocityMagnitudeMph() const;
};
static_assert(sizeof(EaxCar) == 0x120);
static_assert(offsetof(EaxCar, vtable) == 0x00);
static_assert(offsetof(EaxCar, controlFactory) == 0x0c);
static_assert(offsetof(EaxCar, activeRecord) == 0x1c);
static_assert(offsetof(EaxCar, links) == 0x20);
static_assert(offsetof(EaxCar, controls) == 0x24);
static_assert(offsetof(EaxCar, controlMask) == 0x28);
static_assert(offsetof(EaxCar, controlCount) == 0x2c);
static_assert(offsetof(EaxCar, remapState) == 0x30);
static_assert(offsetof(EaxCar, record) == 0x34);
static_assert(offsetof(EaxCar, attached) == 0x38);
static_assert(offsetof(EaxCar, attributes) == 0x48);
static_assert(offsetof(EaxCar, unk_5c) == 0x5c);
static_assert(offsetof(EaxCar, unk_74) == 0x74);
static_assert(offsetof(EaxCar, unk_80) == 0x80);
static_assert(offsetof(EaxCar, controlKind) == 0xa8);
static_assert(offsetof(EaxCar, kind) == 0xb0);
static_assert(offsetof(EaxCar, unk_c8) == 0xc8);
static_assert(offsetof(EaxCar, unk_cc) == 0xcc);
static_assert(offsetof(EaxCar, engineAudio) == 0xd0);
static_assert(offsetof(EaxCar, sampleSelection) == 0xe4);
static_assert(offsetof(EaxCar, turboAudio) == 0xf8);
static_assert(offsetof(EaxCar, engineReference) == 0x10c);
}  // namespace nfs::audio
