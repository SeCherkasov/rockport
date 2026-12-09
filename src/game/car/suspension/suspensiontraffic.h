#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"

namespace nfs::car {
struct SuspensionConstructionSource;
struct SuspensionConstructionOwner;
struct TrafficPlacementContext;

// SuspensionTraffic, as its methods read it (constructor 0x006B20F0). The
// size is the FastMem_Alloc operand of the factory 0x006B6AB0.
struct __attribute__((may_alias)) SuspensionTraffic {
    static unsigned NFS_THISCALL WheelCount(void* wheelInterface);
    void RefreshBehaviorBindings(const void* message);
    static void NFS_THISCALL RefreshBehaviorBindingsEntry(void*, const void*);
    SuspensionTraffic* Construct(SuspensionConstructionSource*);
    static void* NFS_THISCALL ConstructEntry(void*, void** source, void* scratch);
    static void* CreateIncoming(volatile unsigned* originalWord);
    static void* CreateEntry(void** source);
    void CreateWheels(void* context, void (*allocationChanged)(void*, void*, bool));

    void PlaceWheelSupports();
    static void NFS_THISCALL PlaceWheelSupportsEntry(void*);
    static long double NFS_THISCALL ReadAngleTurns(void*, unsigned)
        __attribute__((naked, noipa));
    static long double NFS_THISCALL ReadConfiguredAngleTurns(void*)
        __attribute__((naked, noipa));

    void Destroy();
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned);
    static void* DeleteIncoming(SuspensionTraffic*, const volatile unsigned char*);
    union { unsigned field_0; volatile unsigned primaryTable; };
    unsigned char pad_4[0x4];
    union { unsigned field_8; volatile unsigned secondaryTable; };
    unsigned char pad_c[0x28];
    union { void* field_34; SuspensionConstructionOwner* volatile owner; };
    unsigned char pad_38[0xc];
    int field_44;
    unsigned char pad_48[0x4];
    union { unsigned field_4c; volatile unsigned suspensionTable; };
    union {
        struct {
            unsigned char pad_50[0x84];
            void* field_d4;
            unsigned char pad_d8[0x8];
        };
        struct {
            unsigned char unk_50[0x40];
            union { attrib::CollectionHandle unk_90Collection; attrib::CollectionHandle tireAttributes; };
            union { attrib::CollectionHandle unk_a4Collection; attrib::CollectionHandle brakeAttributes; };
            union { attrib::CollectionHandle unk_b8Collection; attrib::CollectionHandle suspensionAttributes; };
            union { attrib::CollectionHandle unk_ccCollection; attrib::CollectionHandle transmissionAttributes; };
        };
    };
    union { void* field_e0; void* volatile unkInterface_e0; void* volatile boundInterfaceE0; };
    union { void* field_e4; void* volatile unkInterface_e4; void* volatile boundInterfaceE4; };
    union { void* field_e8; void* volatile unkInterface_e8; void* volatile boundInterfaceE8; };
    union { void* field_ec; void* volatile unkInterface_ec; void* volatile boundInterfaceEC; };
    int field_f0;
    union { int field_f4; volatile unsigned supportedWheelCount; };
    float field_f8;
    union {
        struct {
            void* field_fc;
            void* field_100;
            void* field_104;
            void* field_108;
        };
        void* volatile wheels[4];
    };
private:
    void PlaceSupportWheel(TrafficPlacementContext&, unsigned);
};

static_assert(offsetof(SuspensionTraffic, field_0) == 0x0);
static_assert(offsetof(SuspensionTraffic, field_8) == 0x8);
static_assert(offsetof(SuspensionTraffic, field_34) == 0x34);
static_assert(offsetof(SuspensionTraffic, field_44) == 0x44);
static_assert(offsetof(SuspensionTraffic, field_4c) == 0x4c);
static_assert(offsetof(SuspensionTraffic, field_d4) == 0xd4);
static_assert(offsetof(SuspensionTraffic, field_e0) == 0xe0);
static_assert(offsetof(SuspensionTraffic, field_e4) == 0xe4);
static_assert(offsetof(SuspensionTraffic, field_e8) == 0xe8);
static_assert(offsetof(SuspensionTraffic, field_ec) == 0xec);
static_assert(offsetof(SuspensionTraffic, field_f0) == 0xf0);
static_assert(offsetof(SuspensionTraffic, field_f4) == 0xf4);
static_assert(offsetof(SuspensionTraffic, field_f8) == 0xf8);
static_assert(offsetof(SuspensionTraffic, field_fc) == 0xfc);
static_assert(offsetof(SuspensionTraffic, field_100) == 0x100);
static_assert(offsetof(SuspensionTraffic, field_104) == 0x104);
static_assert(offsetof(SuspensionTraffic, field_108) == 0x108);
static_assert(offsetof(SuspensionTraffic, unk_90Collection) == 0x90);
static_assert(offsetof(SuspensionTraffic, unk_a4Collection) == 0xa4);
static_assert(offsetof(SuspensionTraffic, unk_b8Collection) == 0xb8);
static_assert(offsetof(SuspensionTraffic, unk_ccCollection) == 0xcc);
static_assert(offsetof(SuspensionTraffic, wheels) == 0xfc);
static_assert(offsetof(SuspensionTraffic, owner) == 0x34);
static_assert(offsetof(SuspensionTraffic, tireAttributes) == 0x90);
static_assert(offsetof(SuspensionTraffic, brakeAttributes) == 0xa4);
static_assert(offsetof(SuspensionTraffic, suspensionAttributes) == 0xb8);
static_assert(offsetof(SuspensionTraffic, transmissionAttributes) == 0xcc);
static_assert(offsetof(SuspensionTraffic, supportedWheelCount) == 0xf4);
static_assert(sizeof(SuspensionTraffic) == 0x10c);

static_assert(offsetof(SuspensionTraffic, boundInterfaceE0) == 0xe0);
static_assert(offsetof(SuspensionTraffic, boundInterfaceE4) == 0xe4);
static_assert(offsetof(SuspensionTraffic, boundInterfaceE8) == 0xe8);
static_assert(offsetof(SuspensionTraffic, boundInterfaceEC) == 0xec);

}  // namespace nfs::car
