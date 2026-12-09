#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai {

// The class whose vtable is at 0x008921C4, as its methods read it. Its
// constructor 0x0043DAB0 stores tables at +0x0, +0x8, +0x2C and +0x38 and
// builds the part at +0x48 (0x0042E290, table 0x00892130); the methods of
// that table are entered with `this` at +0x48. Offsets are from the bodies
// at 0x0042BD00, 0x00432990, 0x004329A0, 0x004329B0, 0x004329C0,
// 0x00432A30 and 0x00432AB0. The size
// is the operand of FastMem_Alloc in 0x0043DB80 (`push 0xa8`).
// The AIRoadBlock face reads the dword at complete +0x70 (0x00432960).
struct Class_008921C4 {
    static Class_008921C4* Construct(Class_008921C4* storage);
    static Class_008921C4* NFS_THISCALL ConstructEntry(Class_008921C4*, unsigned, unsigned,
                                                     unsigned, unsigned)
        __attribute__((naked, noipa));
    static void* Create(unsigned, unsigned, unsigned);
    static void* CreateEntry(unsigned, unsigned, unsigned) __attribute__((naked, noipa));
    void Destroy();
    static void NFS_THISCALL DestroyEntry(void*) __attribute__((naked, noipa));
    static Class_008921C4* NFS_THISCALL DeleteEntry(void*, unsigned)
        __attribute__((naked, noipa));
    static Class_008921C4* NFS_THISCALL DeleteTaskEntry(void*, unsigned)
        __attribute__((naked, noipa));
    static Class_008921C4* NFS_THISCALL DeleteActivityEntry(void*, unsigned)
        __attribute__((naked, noipa));
    static Class_008921C4* NFS_THISCALL DeleteListenerEntry(void*, unsigned)
        __attribute__((naked, noipa));
    static Class_008921C4* NFS_THISCALL DeleteRoadblockEntry(void*, unsigned)
        __attribute__((naked, noipa));
    // Native AIRoadBlock interface is this+48; published table892130 slot2.
    unsigned char AddRoadblockRecord(unsigned value, unsigned char counted);
    static unsigned char NFS_THISCALL AddRoadblockEntry(void* roadblock, unsigned value,
                                                       unsigned counted)
        __attribute__((naked, noipa));
    static int NFS_THISCALL RoadblockRecordCountEntry(const void* roadblock)
        __attribute__((naked, noipa));
    static void* NFS_THISCALL FindRoadblockEntry(void* roadblock, unsigned key)
        __attribute__((naked, noipa));
    static void NFS_THISCALL SetRoadblockFlagEntry(void*, unsigned)
        __attribute__((naked, noipa));
private:
    struct Lifetime;
    struct Creation;
    static Class_008921C4* ConstructIncoming(Class_008921C4*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void DestroyIncoming(Class_008921C4*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void* CreateIncoming(volatile unsigned*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static Class_008921C4* DeleteIncoming(void*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void ConstructBody(void*);
    static void DestroyBody(void*);
    static void ReleaseLifetimeCredit(void*);
    static void UnwindLifetime(void*);
    static void CreateBody(void*);
    static void ReleaseFailedCreation(void*);
    void RestoreLifetimeTables();
    static unsigned char AddRoadblockIncoming(void* roadblock, volatile unsigned* arguments)
        __attribute__((noipa, force_align_arg_pointer));
    static void* FindRoadblockIncoming(void* roadblock, const volatile unsigned* keyHome)
        __attribute__((noipa, force_align_arg_pointer));
    void* FindRoadblockRecord(const volatile unsigned* keyHome);
public:
    unsigned char pad_0[0x28];
    unsigned field_28;
    unsigned char pad_2c[0x28];
    void** roadblockEntriesBegin;
    void** roadblockEntriesEnd;
    unsigned char field_5c;
    unsigned char pad_5d[0x13];
    unsigned unk_70;
    unsigned char field_74;
    unsigned char pad_75;
    unsigned short field_76;
    unsigned short field_78;
    unsigned short field_7a;
    unsigned char pad_7c[0x4];
    float field_80;
    float field_84;
    unsigned char pad_88[0xc];
    float field_94;
    float field_98;
    float field_9c;
    float field_a0;
    unsigned char field_a4;
    unsigned char pad_a5[0x3];
};
static_assert(offsetof(Class_008921C4, field_28) == 0x28);
static_assert(offsetof(Class_008921C4, roadblockEntriesBegin) == 0x54);
static_assert(offsetof(Class_008921C4, roadblockEntriesEnd) == 0x58);
static_assert(offsetof(Class_008921C4, field_5c) == 0x5c);
static_assert(offsetof(Class_008921C4, unk_70) == 0x70);
static_assert(offsetof(Class_008921C4, field_74) == 0x74);
static_assert(offsetof(Class_008921C4, field_76) == 0x76);
static_assert(offsetof(Class_008921C4, field_78) == 0x78);
static_assert(offsetof(Class_008921C4, field_7a) == 0x7a);
static_assert(offsetof(Class_008921C4, field_80) == 0x80);
static_assert(offsetof(Class_008921C4, field_84) == 0x84);
static_assert(offsetof(Class_008921C4, field_94) == 0x94);
static_assert(offsetof(Class_008921C4, field_98) == 0x98);
static_assert(offsetof(Class_008921C4, field_9c) == 0x9c);
static_assert(offsetof(Class_008921C4, field_a0) == 0xa0);
static_assert(offsetof(Class_008921C4, field_a4) == 0xa4);

static_assert(sizeof(Class_008921C4) == 0xa8);

}  // namespace nfs::ai
