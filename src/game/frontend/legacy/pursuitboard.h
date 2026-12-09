#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

// PursuitBoard, as its methods read it. Offsets are from the bodies at
// 0x0057AEE0 (and its helper that puts the widgets away), whose `this` is
// the object, and 0x00568D60, 0x00595A40, 0x00595AF0, whose `this` is the
// subobject at +0x30 (table 0x008A2428, laid there by the constructor
// 0x0059FC80) and whose offsets are counted back to the object here. The
// word at +0x54 is written as a word by 0x00568D50 (+0x24 of the subobject)
// and read as a float by 0x0057AEE0, so it stays At<>. The size is not
// known (no constructor read). A field is declared only where every body
// reads it as one type; the rest stay At<>.
struct __attribute__((may_alias)) PursuitBoard {
    unsigned char pad_0[0x10];
    void* field_10;
    unsigned char pad_14[0x24];
    unsigned char field_38;
    unsigned char pad_39[0x3];
    float field_3c;
    float field_40;
    float field_44;
    unsigned char pad_48[0x4];
    float field_4c;
    float field_50;
    unsigned char pad_54[0x4];
    union { int field_58; int numCopsInPursuit; };
    int field_5c;
    union { int field_60; int numCopsDamaged; };
    unsigned char pad_64[0x4];
    unsigned char field_68;
    unsigned char pad_69[0x3];
    int field_6c;
    void* field_70;
    void* field_74;
    void* field_78;
    void* field_7c;
    void* field_80;
    unsigned char pad_84[0x4];
    void* field_88;
    void* field_8c;
    void* field_90;
    void* field_94;
    union { void* field_98; void* copsDamagedIndicator; };
    void* field_9c;
    void* field_a0;
    void* field_a4;
    void* field_a8;
    void* field_ac;
    void* field_b0;
    void* field_b4;
    void* field_b8;
    void* field_bc;
    float field_c0;
    float field_c4;
    unsigned char pad_c8[0x4];
    float field_cc;
    float field_d0;
    float field_d4;

    void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls")))
        SetNumCopsInPursuit(const volatile int& count);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetNumCopsInPursuitEntry(void* observer, int count);

    void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls")))
        SetNumCopsDamaged(const volatile int& count);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetNumCopsDamagedEntry(void* observer, int count);
};
static_assert(offsetof(PursuitBoard, field_10) == 0x10);
static_assert(offsetof(PursuitBoard, field_38) == 0x38);
static_assert(offsetof(PursuitBoard, field_3c) == 0x3c);
static_assert(offsetof(PursuitBoard, field_40) == 0x40);
static_assert(offsetof(PursuitBoard, field_44) == 0x44);
static_assert(offsetof(PursuitBoard, field_4c) == 0x4c);
static_assert(offsetof(PursuitBoard, field_50) == 0x50);
static_assert(offsetof(PursuitBoard, field_58) == 0x58);
static_assert(offsetof(PursuitBoard, numCopsInPursuit) == 0x58);
static_assert(offsetof(PursuitBoard, field_5c) == 0x5c);
static_assert(offsetof(PursuitBoard, field_60) == 0x60);
static_assert(offsetof(PursuitBoard, numCopsDamaged) == 0x60);
static_assert(offsetof(PursuitBoard, field_68) == 0x68);
static_assert(offsetof(PursuitBoard, field_6c) == 0x6c);
static_assert(offsetof(PursuitBoard, field_70) == 0x70);
static_assert(offsetof(PursuitBoard, field_74) == 0x74);
static_assert(offsetof(PursuitBoard, field_78) == 0x78);
static_assert(offsetof(PursuitBoard, field_7c) == 0x7c);
static_assert(offsetof(PursuitBoard, field_80) == 0x80);
static_assert(offsetof(PursuitBoard, field_88) == 0x88);
static_assert(offsetof(PursuitBoard, field_8c) == 0x8c);
static_assert(offsetof(PursuitBoard, field_90) == 0x90);
static_assert(offsetof(PursuitBoard, field_94) == 0x94);
static_assert(offsetof(PursuitBoard, field_98) == 0x98);
static_assert(offsetof(PursuitBoard, copsDamagedIndicator) == 0x98);
static_assert(offsetof(PursuitBoard, field_9c) == 0x9c);
static_assert(offsetof(PursuitBoard, field_a0) == 0xa0);
static_assert(offsetof(PursuitBoard, field_a4) == 0xa4);
static_assert(offsetof(PursuitBoard, field_a8) == 0xa8);
static_assert(offsetof(PursuitBoard, field_ac) == 0xac);
static_assert(offsetof(PursuitBoard, field_b0) == 0xb0);
static_assert(offsetof(PursuitBoard, field_b4) == 0xb4);
static_assert(offsetof(PursuitBoard, field_b8) == 0xb8);
static_assert(offsetof(PursuitBoard, field_bc) == 0xbc);
static_assert(offsetof(PursuitBoard, field_c0) == 0xc0);
static_assert(offsetof(PursuitBoard, field_c4) == 0xc4);
static_assert(offsetof(PursuitBoard, field_cc) == 0xcc);
static_assert(offsetof(PursuitBoard, field_d0) == 0xd0);
static_assert(offsetof(PursuitBoard, field_d4) == 0xd4);

}  // namespace nfs::frontend
