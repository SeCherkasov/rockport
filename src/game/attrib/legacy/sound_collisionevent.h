#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::attrib {

struct CollectionHandle;

// Sound::CollisionEvent, as its methods read it. Offsets are from the bodies
// at 0x004C3E80 and 0x004C7650. Only the observed fields are described;
// no complete object or inheritance layout is claimed.
struct __attribute__((may_alias)) Sound_CollisionEvent {
    unsigned field_0;
    unsigned char pad_4[0xc];
    unsigned field_10;
    float field_14;
    float field_18;
    unsigned char pad_1c[4];
    unsigned field_20;
    float field_24;
    float field_28;
    unsigned char pad_2c[4];
    unsigned field_30;
    float field_34;
    float field_38;
    unsigned char pad_3c[4];
    float field_40;
    unsigned char pad_44[0xc];
    unsigned field_50;
    unsigned field_54;
    unsigned char pad_58[0x28];
    unsigned field_80;
    unsigned char pad_84[0x1c];
    unsigned field_a0;
    float field_a4;
    float field_a8;
    unsigned char pad_ac[0x24];
    int field_d0;
    int field_d4;
    unsigned field_d8;
    unsigned char pad_dc[0x4];
    unsigned field_e0;
    unsigned char pad_e4[0x8];
    unsigned field_ec;
    unsigned field_f0;
    unsigned field_f4;
    unsigned field_f8;
    unsigned char field_fc;
    unsigned char pad_fd[0x3];
    unsigned field_100;
    unsigned field_104;
    unsigned field_108;

    int Configure(const float* first, const float* second, const float* third,
                  unsigned scalarBits);
    static int NFS_THISCALL ConfigureEntry(Sound_CollisionEvent*, const float*,
                                          const float*, const float*, unsigned)
        __attribute__((naked, noipa));
    void Destroy();
    static void NFS_THISCALL DestroyEntry(Sound_CollisionEvent*)
        __attribute__((naked, noipa));
    static Sound_CollisionEvent* NFS_THISCALL DeleteEntry(Sound_CollisionEvent*, unsigned)
        __attribute__((naked, noipa));

    static Sound_CollisionEvent* NFS_THISCALL Initialize(
        Sound_CollisionEvent* event, const void* source, unsigned char mode)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL InitializeImpact(
        Sound_CollisionEvent* event, CollectionHandle* handle)
        __attribute__((force_align_arg_pointer));

private:
    static int ConfigureIncoming(Sound_CollisionEvent*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void PublishConfiguration(Sound_CollisionEvent*, const float*,
                                     const volatile unsigned*) __attribute__((noipa));
    static int ScaleConfiguration(const volatile unsigned*)
        __attribute__((naked, noipa));
    void RefreshConfiguration(const float*) __attribute__((noipa));
    struct DestructionFrame;
    struct Destruction;
    static void DestroyIncoming(Sound_CollisionEvent*, DestructionFrame*)
        __attribute__((noipa, force_align_arg_pointer));
    static Sound_CollisionEvent* DeleteIncoming(
        Sound_CollisionEvent*, const volatile unsigned&)
        __attribute__((noipa, force_align_arg_pointer));
    static void ReleaseEventState(void*);
    static void ReleaseRemaining(void*);
    static void ReleaseFailedReference(void*);
    static unsigned InitializeEventState(Sound_CollisionEvent* event,
                                          const void* source);
    static void AccumulateEventFlags(Sound_CollisionEvent* event,
                                     CollectionHandle* bound, unsigned owner);
    static int CountImpactGroups(CollectionHandle* handle, int (&counts)[5]);
    static void PublishImpactSelection(Sound_CollisionEvent* event,
                                        CollectionHandle* handle, int group,
                                        int index);
};

static_assert(offsetof(Sound_CollisionEvent, field_0) == 0x0);
static_assert(offsetof(Sound_CollisionEvent, field_10) == 0x10);
static_assert(offsetof(Sound_CollisionEvent, field_14) == 0x14);
static_assert(offsetof(Sound_CollisionEvent, field_18) == 0x18);
static_assert(offsetof(Sound_CollisionEvent, field_20) == 0x20);
static_assert(offsetof(Sound_CollisionEvent, field_24) == 0x24);
static_assert(offsetof(Sound_CollisionEvent, field_28) == 0x28);
static_assert(offsetof(Sound_CollisionEvent, field_30) == 0x30);
static_assert(offsetof(Sound_CollisionEvent, field_34) == 0x34);
static_assert(offsetof(Sound_CollisionEvent, field_38) == 0x38);
static_assert(offsetof(Sound_CollisionEvent, field_40) == 0x40);
static_assert(offsetof(Sound_CollisionEvent, field_50) == 0x50);
static_assert(offsetof(Sound_CollisionEvent, field_54) == 0x54);
static_assert(offsetof(Sound_CollisionEvent, field_80) == 0x80);
static_assert(offsetof(Sound_CollisionEvent, field_a0) == 0xa0);
static_assert(offsetof(Sound_CollisionEvent, field_a4) == 0xa4);
static_assert(offsetof(Sound_CollisionEvent, field_a8) == 0xa8);
static_assert(offsetof(Sound_CollisionEvent, field_d0) == 0xd0);
static_assert(offsetof(Sound_CollisionEvent, field_d4) == 0xd4);
static_assert(offsetof(Sound_CollisionEvent, field_d8) == 0xd8);
static_assert(offsetof(Sound_CollisionEvent, field_e0) == 0xe0);
static_assert(offsetof(Sound_CollisionEvent, field_ec) == 0xec);
static_assert(offsetof(Sound_CollisionEvent, field_f0) == 0xf0);
static_assert(offsetof(Sound_CollisionEvent, field_f4) == 0xf4);
static_assert(offsetof(Sound_CollisionEvent, field_f8) == 0xf8);
static_assert(offsetof(Sound_CollisionEvent, field_fc) == 0xfc);
static_assert(offsetof(Sound_CollisionEvent, field_100) == 0x100);
static_assert(offsetof(Sound_CollisionEvent, field_104) == 0x104);
static_assert(offsetof(Sound_CollisionEvent, field_108) == 0x108);

}  // namespace nfs::attrib
