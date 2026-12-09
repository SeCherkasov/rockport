#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"

namespace nfs::car {

// Wheel, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
struct __attribute__((may_alias)) Wheel {
    // Reset owns no allocation. Native entry keeps the 0x3c-byte builder
    // scratch at its original stack address and returns its full raw EAX.
    unsigned ResetContactState();
    unsigned ResetContactState(unsigned* scratch);
    static unsigned NFS_THISCALL ResetContactEntry(Wheel*);
    unsigned char pad_0[0x3c];
    unsigned field_3c;
    unsigned field_40;
    unsigned field_44;
    unsigned field_48;
    unsigned char pad_4c[0xc];
    unsigned field_58;
    unsigned field_5c;
    unsigned field_60;
    unsigned field_64;
    unsigned field_68;
    unsigned char pad_6c[0xc];
    unsigned field_78;
    unsigned char pad_7c[0x10];
    unsigned field_8c;
    unsigned field_90;
    unsigned field_94;
    unsigned char pad_98[0x4];
    attrib::CollectionHandle surfaceAttributes;
    unsigned field_b0;
    unsigned field_b4;
    unsigned field_b8;
    unsigned field_bc;
    unsigned field_c0;
};
static_assert(offsetof(Wheel, field_3c) == 0x3c);
static_assert(offsetof(Wheel, field_40) == 0x40);
static_assert(offsetof(Wheel, field_44) == 0x44);
static_assert(offsetof(Wheel, field_48) == 0x48);
static_assert(offsetof(Wheel, field_58) == 0x58);
static_assert(offsetof(Wheel, field_5c) == 0x5c);
static_assert(offsetof(Wheel, field_60) == 0x60);
static_assert(offsetof(Wheel, field_64) == 0x64);
static_assert(offsetof(Wheel, field_68) == 0x68);
static_assert(offsetof(Wheel, field_78) == 0x78);
static_assert(offsetof(Wheel, field_8c) == 0x8c);
static_assert(offsetof(Wheel, field_90) == 0x90);
static_assert(offsetof(Wheel, field_94) == 0x94);
static_assert(offsetof(Wheel, surfaceAttributes) == 0x9c);
static_assert(offsetof(Wheel, field_b0) == 0xb0);
static_assert(offsetof(Wheel, field_b4) == 0xb4);
static_assert(offsetof(Wheel, field_b8) == 0xb8);
static_assert(offsetof(Wheel, field_bc) == 0xbc);
static_assert(offsetof(Wheel, field_c0) == 0xc0);
static_assert(sizeof(Wheel) == 0xc4);

}  // namespace nfs::car
