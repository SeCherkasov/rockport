#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

// World, as its methods read it. Offsets are from the bodies at 0x0074D1F0,
// 0x0074D2C0; allocation at the known startup seat is 0x120 bytes.
// This is a proven prefix, not a complete object-size claim. A field is declared
// only where every body reads it as one type; the rest stay At<>.
struct World {
    // Build and publish the root ring, then establish the original state words.
    static void* NFS_THISCALL Initialize(void* storage);
    // Drain the root ring, clear its publication, then repeat the original pass.
    static void NFS_THISCALL Destroy(void* storage);
    // Preserve the native scalar deleting-destructor flag and full-self reply.
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);

    void* field_0;
    void* field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned char pad_10[0x4];
    unsigned field_14;
    unsigned field_18;
    unsigned char pad_1c[0x54];
    unsigned field_70;
    unsigned field_74;
    unsigned field_78;
    unsigned field_7c;
    unsigned field_80;
    unsigned field_84;
    unsigned field_88;
    unsigned field_8c;
    unsigned field_90;
    unsigned field_94;
    unsigned field_98;
    unsigned field_9c;
    unsigned field_a0;
    unsigned field_a4;
    unsigned field_a8;
    unsigned field_ac;
    unsigned field_b0;
    unsigned field_b4;
    unsigned field_b8;
    unsigned field_bc;
    unsigned field_c0;
    unsigned field_c4;
    unsigned field_c8;
    unsigned field_cc;
    unsigned field_d0;
    unsigned field_d4;
    unsigned field_d8;
    unsigned field_dc;
    unsigned field_e0;
    unsigned field_e4;
    unsigned field_e8;
    unsigned field_ec;
    unsigned field_f0;
    unsigned field_f4;
    unsigned field_f8;
    unsigned field_fc;
    unsigned field_100;
    unsigned field_104;
    unsigned char pad_108[0x4];
    unsigned field_10c;
    unsigned field_110;
};
static_assert(offsetof(World, field_0) == 0x0);
static_assert(offsetof(World, field_4) == 0x4);
static_assert(offsetof(World, field_8) == 0x8);
static_assert(offsetof(World, field_c) == 0xc);
static_assert(offsetof(World, field_14) == 0x14);
static_assert(offsetof(World, field_18) == 0x18);
static_assert(offsetof(World, field_70) == 0x70);
static_assert(offsetof(World, field_74) == 0x74);
static_assert(offsetof(World, field_78) == 0x78);
static_assert(offsetof(World, field_7c) == 0x7c);
static_assert(offsetof(World, field_80) == 0x80);
static_assert(offsetof(World, field_84) == 0x84);
static_assert(offsetof(World, field_88) == 0x88);
static_assert(offsetof(World, field_8c) == 0x8c);
static_assert(offsetof(World, field_90) == 0x90);
static_assert(offsetof(World, field_94) == 0x94);
static_assert(offsetof(World, field_98) == 0x98);
static_assert(offsetof(World, field_9c) == 0x9c);
static_assert(offsetof(World, field_a0) == 0xa0);
static_assert(offsetof(World, field_a4) == 0xa4);
static_assert(offsetof(World, field_a8) == 0xa8);
static_assert(offsetof(World, field_ac) == 0xac);
static_assert(offsetof(World, field_b0) == 0xb0);
static_assert(offsetof(World, field_b4) == 0xb4);
static_assert(offsetof(World, field_b8) == 0xb8);
static_assert(offsetof(World, field_bc) == 0xbc);
static_assert(offsetof(World, field_c0) == 0xc0);
static_assert(offsetof(World, field_c4) == 0xc4);
static_assert(offsetof(World, field_c8) == 0xc8);
static_assert(offsetof(World, field_cc) == 0xcc);
static_assert(offsetof(World, field_d0) == 0xd0);
static_assert(offsetof(World, field_d4) == 0xd4);
static_assert(offsetof(World, field_d8) == 0xd8);
static_assert(offsetof(World, field_dc) == 0xdc);
static_assert(offsetof(World, field_e0) == 0xe0);
static_assert(offsetof(World, field_e4) == 0xe4);
static_assert(offsetof(World, field_e8) == 0xe8);
static_assert(offsetof(World, field_ec) == 0xec);
static_assert(offsetof(World, field_f0) == 0xf0);
static_assert(offsetof(World, field_f4) == 0xf4);
static_assert(offsetof(World, field_f8) == 0xf8);
static_assert(offsetof(World, field_fc) == 0xfc);
static_assert(offsetof(World, field_100) == 0x100);
static_assert(offsetof(World, field_104) == 0x104);
static_assert(offsetof(World, field_10c) == 0x10c);
static_assert(offsetof(World, field_110) == 0x110);

}  // namespace nfs::world
