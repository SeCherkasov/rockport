#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::car {

// DamageCopCar, as its methods read it. OnTask 0x006B6730 sits in the
// table 0x008AD430 the constructor 0x006B9D90 lays at +0x8, so its `this` is
// counted back by 8. The size is not known.
struct __attribute__((may_alias)) DamageCopCar {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x21];
    unsigned char field_2d;
    unsigned char pad_2e[0x6];
    void* field_34;
    unsigned char pad_38[0x10];
    void* field_48;
    unsigned field_4c;
    unsigned char pad_50[0x4];
    unsigned field_54;
    unsigned field_58;
    unsigned char pad_5c[0x4];
    unsigned field_60;
    unsigned char pad_64[0x8];
    unsigned field_6c;
    unsigned char pad_70[0x48];
    float uprightTime;
    void* field_bc;

    static DamageCopCar* Construct(DamageCopCar*, void* source, unsigned scratch);
    // The native second argument home becomes the published task hash cell.
    static DamageCopCar* NFS_THISCALL ConstructEntry(DamageCopCar*, void*, unsigned)
        __attribute__((naked, noipa));

    // Own destruction returns the physical EAX of the established void base.
    static unsigned NFS_THISCALL DestroyEntry(DamageCopCar*)
        __attribute__((noipa, force_align_arg_pointer));
    // Keep the actual flags home until destruction has returned, TC1/RET4.
    static DamageCopCar* NFS_THISCALL DeleteEntry(DamageCopCar*, unsigned)
        __attribute__((naked, noipa));
    static DamageCopCar* NFS_THISCALL DeleteFrom08(void*, unsigned)
        __attribute__((naked, noipa));
    static DamageCopCar* NFS_THISCALL DeleteFrom4C(void*, unsigned)
        __attribute__((naked, noipa));
    static DamageCopCar* NFS_THISCALL DeleteFrom58(void*, unsigned)
        __attribute__((naked, noipa));
    static DamageCopCar* NFS_THISCALL DeleteFrom60(void*, unsigned)
        __attribute__((naked, noipa));

    // The damage listener at owner +0x4C preserves the common reset's EAX.
    static unsigned NFS_THISCALL ResetDamageEntry(void* listener)
        __attribute__((naked, noipa));

    // ECX is the complete damage object; one raw dt word, callee RET4.
    static unsigned NFS_THISCALL CheckUprightEntry(DamageCopCar*, unsigned)
        __attribute__((naked, noipa));
    // Published task face is eight bytes into the damage object, TC2/RET8.
    static unsigned NFS_THISCALL OnTaskEntry(void*, unsigned, unsigned)
        __attribute__((naked, noipa));
private:
    struct Destruction;
    static DamageCopCar* DeleteIncoming(DamageCopCar*, const volatile unsigned char*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned ResetDamageOwner(DamageCopCar*)
        __attribute__((noipa, force_align_arg_pointer));
    struct Construction;
    static DamageCopCar* ConstructIncoming(DamageCopCar*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned CheckUpright(DamageCopCar*, const volatile float&, volatile unsigned&)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned OnTaskIncoming(DamageCopCar*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(DamageCopCar, field_0) == 0x0);
static_assert(offsetof(DamageCopCar, field_8) == 0x8);
static_assert(offsetof(DamageCopCar, field_2d) == 0x2d);
static_assert(offsetof(DamageCopCar, field_34) == 0x34);
static_assert(offsetof(DamageCopCar, field_48) == 0x48);
static_assert(offsetof(DamageCopCar, field_4c) == 0x4c);
static_assert(offsetof(DamageCopCar, field_54) == 0x54);
static_assert(offsetof(DamageCopCar, field_58) == 0x58);
static_assert(offsetof(DamageCopCar, field_60) == 0x60);
static_assert(offsetof(DamageCopCar, field_6c) == 0x6c);
static_assert(offsetof(DamageCopCar, uprightTime) == 0xb8);
static_assert(offsetof(DamageCopCar, field_bc) == 0xbc);

}  // namespace nfs::car
