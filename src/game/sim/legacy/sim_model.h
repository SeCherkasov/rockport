#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car { struct SmackableTrigger; }

namespace nfs::sim {

// Sim::Model, counted from the start of the object. The constructor
// 0x006722C0 lays its tables at +0x00 (0x008A99F4), +0x08 (0x008A99EC),
// +0x2C (0x008A99D0), +0x34 (0x008A9950), +0x40 (0x008A9944) and +0x94
// (0x008A9928); the derived constructors 0x0067BAA0 and 0x0067BC20 put
// 0x008A9CB8 and 0x008A9DD8 at +0x34. Attach 0x006FC150 is slot 1 of the
// +0x2C table and steps back by 0x2C; the bodies of the +0x34 table
// (0x0066B100, 0x00672760, 0x006727A0, 0x006727D0, 0x00677540) step back
// by 0x34. A field is declared only where every body reads it as one
// type; the rest stay At<>. The size is not known.
// The fields at +0x0, +0x8, +0x2C, +0x34, +0x3C, +0x40, +0x58, +0x5C,
// +0x64, +0x68, +0x9C, +0xAC, +0xB8, +0xBC, +0xC0, +0xC4, +0xD8, +0xEC,
// +0xF0 are from the bodies at 0x0066B080, 0x0066B2A0, 0x0066B380,
// 0x006722C0, 0x00672840, 0x0067BAA0, 0x0067BC20, 0x006E9F80.
struct Sim_Model {
    int FindPartIndex(const unsigned* key) __attribute__((noipa));
    void* BuildPart(unsigned key, unsigned entry, unsigned collectionKey) __attribute__((noipa));
    // Published receiver is the +0x34 face; reply is the new +0x34 face.
    static unsigned NFS_THISCALL BuildPartEntry(void*, unsigned, unsigned, unsigned)
        __attribute__((naked, noipa));
    static int NFS_THISCALL FindPartIndexEntry(Sim_Model*, const unsigned*)
        __attribute__((naked, noipa));
    unsigned PlaceTrigger(const float* matrix, unsigned mode) __attribute__((noipa));
    unsigned PlaceTriggerEnabled(const float* matrix, unsigned enabled) __attribute__((noipa));
    static unsigned NFS_THISCALL PlaceTriggerEntry(Sim_Model*, const float*, unsigned)
        __attribute__((naked, noipa));
    // This published face starts 0x9c bytes above the model base.
    static unsigned NFS_THISCALL PlaceTriggerEnabledEntry(void*, const float*, unsigned)
        __attribute__((naked, noipa));
    unsigned ClearPartMark(const unsigned* key) __attribute__((noipa));
    unsigned SetPartMark(const unsigned* key) __attribute__((noipa));
    unsigned TestPartMark(const unsigned* key) __attribute__((noipa));
    unsigned PublishReading() __attribute__((noipa));
    // Published base-object receiver, own table slot 2 (not the +34 face).
    static unsigned NFS_THISCALL PublishReadingEntry(Sim_Model*)
        __attribute__((naked, noipa));
    unsigned SpawnSmackable(const float* transform, unsigned drop) __attribute__((noipa));
    // The derived model's published spawn handler starts at owner+E4.
    static unsigned NFS_THISCALL SpawnSmackableEntry(void*, const float*, unsigned)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL ClearPartMarkEntry(void*, const unsigned*)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL SetPartMarkEntry(void*, const unsigned*)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL TestPartMarkEntry(void*, const unsigned*)
        __attribute__((naked, noipa));
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x20];
    unsigned field_2c;
    unsigned char pad_30[0x4];
    unsigned field_34;
    unsigned char pad_38[0x4];
    union { void* field_3c; void* triggerOwner; };
    unsigned field_40;
    unsigned char pad_44[0x4];
    unsigned char field_48;
    unsigned char pad_49[0xf];
    unsigned field_58;
    void* field_5c;
    void* field_60;
    float field_64;
    unsigned char field_68;
    unsigned char pad_69[0x33];
    unsigned field_9c;
    unsigned char pad_a0[0xc];
    void* field_ac;
    unsigned char pad_b0[0x8];
    unsigned field_b8;
    unsigned field_bc;
    unsigned field_c0;
    float field_c4;
    void* field_c8;
    unsigned char pad_cc[0x4];
    union { void* field_d0; car::SmackableTrigger* trigger; };
    unsigned char pad_d4[0x4];
    unsigned short field_d8;
    unsigned char pad_da[0x2];
    union { unsigned field_dc; unsigned markedPartsMask; };
    unsigned char pad_e0[0xc];
    unsigned char field_ec;
    unsigned char pad_ed[0x3];
    void* field_f0;

private:
    static unsigned PublishReadingIncoming(Sim_Model*, unsigned, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void RunReadingPublication(void*);
    static void ReleaseReadingPublication(void*);
    static unsigned SpawnSmackableIncoming(unsigned, unsigned, const volatile unsigned*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned BuildPartIncoming(Sim_Model*, volatile unsigned*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static int FindPartIndexIncoming(Sim_Model*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned ClearPartMarkIncoming(void*, const unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned SetPartMarkIncoming(void*, const unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned TestPartMarkIncoming(void*, const unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void RunTriggerPlacement(void*);
    static unsigned PlaceTriggerIncoming(Sim_Model*, const volatile unsigned*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned PlaceTriggerEnabledIncoming(void*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(Sim_Model, field_0) == 0x0);
static_assert(offsetof(Sim_Model, field_8) == 0x8);
static_assert(offsetof(Sim_Model, field_2c) == 0x2c);
static_assert(offsetof(Sim_Model, field_34) == 0x34);
static_assert(offsetof(Sim_Model, field_3c) == 0x3c);
static_assert(offsetof(Sim_Model, triggerOwner) == 0x3c);
static_assert(offsetof(Sim_Model, field_40) == 0x40);
static_assert(offsetof(Sim_Model, field_48) == 0x48);
static_assert(offsetof(Sim_Model, field_58) == 0x58);
static_assert(offsetof(Sim_Model, field_5c) == 0x5c);
static_assert(offsetof(Sim_Model, field_60) == 0x60);
static_assert(offsetof(Sim_Model, field_64) == 0x64);
static_assert(offsetof(Sim_Model, field_68) == 0x68);
static_assert(offsetof(Sim_Model, field_9c) == 0x9c);
static_assert(offsetof(Sim_Model, field_ac) == 0xac);
static_assert(offsetof(Sim_Model, field_b8) == 0xb8);
static_assert(offsetof(Sim_Model, field_bc) == 0xbc);
static_assert(offsetof(Sim_Model, field_c0) == 0xc0);
static_assert(offsetof(Sim_Model, field_c4) == 0xc4);
static_assert(offsetof(Sim_Model, field_c8) == 0xc8);
static_assert(offsetof(Sim_Model, field_d0) == 0xd0);
static_assert(offsetof(Sim_Model, trigger) == 0xd0);
static_assert(offsetof(Sim_Model, field_d8) == 0xd8);
static_assert(offsetof(Sim_Model, field_dc) == 0xdc);
static_assert(offsetof(Sim_Model, markedPartsMask) == 0xdc);
static_assert(offsetof(Sim_Model, field_ec) == 0xec);
static_assert(offsetof(Sim_Model, field_f0) == 0xf0);

}  // namespace nfs::sim
