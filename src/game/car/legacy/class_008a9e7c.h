#pragma once

#include "game/sim/registered_interface.h"

#include <cstddef>

namespace nfs::car {

// The class whose vtable is at 0x008A9E7C, as its methods read it, from the
// pointer to the table. The table is proven by the bodies: 0x0066B5E0 is a
// slot of the table; 0x0067BE90 stores the table in [this] (at 0x0067BEB6).
// Offsets are from the bodies at 0x0066B5E0, 0x0067BE90; the size is not
// known.
struct Class_008A9E7C {
    // Native scalar deletion takes the flags word by value.
    static void* NFS_THISCALL Delete(void* self, unsigned flags)
        __attribute__((force_align_arg_pointer));
    static int NFS_THISCALL ReadSceneryValue(const sim::RegisteredInterface* registration);

    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x20];
    unsigned field_2c;
    unsigned char pad_30[0x4];
    unsigned field_34;
    unsigned char pad_38[0x8];
    unsigned field_40;
    unsigned char pad_44[0x50];
    unsigned field_94;
    unsigned char pad_98[0x4];
    unsigned field_9c;
    unsigned char pad_a0[0x40];
    void* field_e0;
    sim::RegisteredInterface sceneryRegistration;
    unsigned char field_ec;
    unsigned char pad_ed[0x3];
    void* field_f0;
};
static_assert(offsetof(Class_008A9E7C, field_0) == 0x0);
static_assert(offsetof(Class_008A9E7C, field_8) == 0x8);
static_assert(offsetof(Class_008A9E7C, field_2c) == 0x2c);
static_assert(offsetof(Class_008A9E7C, field_34) == 0x34);
static_assert(offsetof(Class_008A9E7C, field_40) == 0x40);
static_assert(offsetof(Class_008A9E7C, field_94) == 0x94);
static_assert(offsetof(Class_008A9E7C, field_9c) == 0x9c);
static_assert(offsetof(Class_008A9E7C, field_e0) == 0xe0);
static_assert(offsetof(Class_008A9E7C, sceneryRegistration) == 0xe4);
static_assert(offsetof(Class_008A9E7C, field_ec) == 0xec);
static_assert(offsetof(Class_008A9E7C, field_f0) == 0xf0);

}  // namespace nfs::car
