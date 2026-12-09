#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::car {

// Proven prefix used by the zone lifecycle. The allocation extent is unknown.
struct VehiclePartDamageZone {
    int field_0;
    unsigned short field_4;
    unsigned char unk_6[2];
    unsigned unk_8;
    unsigned* volatile field_c;
    unsigned* volatile field_10;
    unsigned* volatile field_14;

    static VehiclePartDamageZone* NFS_THISCALL ConstructEntry(
        VehiclePartDamageZone*, unsigned, const void*) __attribute__((naked, noipa));
    static unsigned NFS_THISCALL DestroyEntry(VehiclePartDamageZone*)
        __attribute__((naked, noipa));
    static VehiclePartDamageZone* NFS_THISCALL DeleteEntry(
        VehiclePartDamageZone*, unsigned) __attribute__((naked, noipa));

private:
    struct Lifetime;
    void ClearStorage() __attribute__((noipa));
    static VehiclePartDamageZone* ConstructIncoming(VehiclePartDamageZone*,
        volatile unsigned*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned DestroyIncoming(VehiclePartDamageZone*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static VehiclePartDamageZone* DeleteIncoming(VehiclePartDamageZone*,
        const volatile unsigned char*) __attribute__((noipa, force_align_arg_pointer));
};

static_assert(offsetof(VehiclePartDamageZone, field_0) == 0x0);
static_assert(offsetof(VehiclePartDamageZone, field_4) == 0x4);
static_assert(offsetof(VehiclePartDamageZone, unk_6) == 0x6);
static_assert(offsetof(VehiclePartDamageZone, unk_8) == 0x8);
static_assert(offsetof(VehiclePartDamageZone, field_c) == 0xc);
static_assert(offsetof(VehiclePartDamageZone, field_10) == 0x10);
static_assert(offsetof(VehiclePartDamageZone, field_14) == 0x14);

}  // namespace nfs::car
