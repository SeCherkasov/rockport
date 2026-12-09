#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"

namespace nfs::car {

struct SuspensionConstructionOwner;
struct SuspensionConstructionSource;
struct TrailerRideArguments;
struct TrailerPlacementContext;
struct TrailerOwnerInterface;

// SuspensionTrailer, as its methods read it. The constructor 0x006B2C00
// sets the tables at +0x00 (0x008ABD60), +0x08 and +0x4C (0x008ABCE0).
// Offsets are from the bodies at 0x00690B30 and 0x006B2C00; +0x90, +0xA4
// and +0xB8 are the three handles the constructor binds (only their
// addresses are taken). The size is the FastMem_Alloc operand of the
// factory 0x006B6BF0 (`push 0x104`).
struct __attribute__((may_alias)) SuspensionTrailer {
    static unsigned NFS_THISCALL WheelCount(void* wheelInterface);
    void RefreshBehaviorBindings(const void* message);
    static void NFS_THISCALL RefreshBehaviorBindingsEntry(void*, const void*);
    SuspensionTrailer* Construct(SuspensionConstructionSource*);
    static void* NFS_THISCALL ConstructEntry(void*, void** source, void*);
    static void* CreateIncoming(volatile unsigned*);
    static void* CreateEntry(void**);
    void CreateWheels(void* context, void (*allocationChanged)(void*, void*, bool));
    void PlaceWheelSupports();
    void ComputeRideCorrection(TrailerRideArguments&);
    static void NFS_THISCALL PublishRideCorrectionEntry(SuspensionTrailer*, void*);
    static void NFS_THISCALL UpdateWheelStateEntry(SuspensionTrailer*, unsigned stepBits);
    static void NFS_THISCALL PlaceWheelSupportsEntry(void*);
    static void NFS_THISCALL ComputeRideCorrectionEntry(void*, float, void*);

    void Destroy();
    static void NFS_THISCALL DestroyEntry(void*);
    static unsigned NFS_THISCALL ForwardToOwner(const volatile unsigned* interfaceTable, unsigned);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned);
    static void* DeleteIncoming(SuspensionTrailer*, const volatile unsigned char*);
    union { unsigned field_0; volatile unsigned primaryTable; };
    unsigned char pad_4[0x4];
    union { unsigned field_8; volatile unsigned secondaryTable; };
    unsigned char pad_c[0x28];
    union { void* field_34; SuspensionConstructionOwner* volatile owner; };
    unsigned char pad_38[0xc];
    union { int field_44; volatile int unk_44; };
    TrailerOwnerInterface* volatile ownerInterface;
    union { unsigned field_4c; volatile unsigned suspensionTable; };
    unsigned char unk_50[0x1c];
    unsigned unk_6c;
    unsigned char unk_70[0x20];
    union {
        struct { unsigned char field_90; unsigned char pad_91[0x13]; };
        attrib::CollectionHandle unk_90Collection;
        attrib::CollectionHandle tireAttributes;
    };
    union {
        struct { unsigned char field_a4; unsigned char pad_a5[0x13]; };
        attrib::CollectionHandle unk_a4Collection;
        attrib::CollectionHandle brakeAttributes;
    };
    union {
        struct { unsigned char field_b8; unsigned char pad_b9[0x13]; };
        attrib::CollectionHandle unk_b8Collection;
        attrib::CollectionHandle suspensionAttributes;
        struct { unsigned char unk_b8[8]; void* volatile rideHeightAttributes; unsigned char unk_c4[8]; };
    };
    union { void* field_cc; void* volatile unkInterface_cc; void* volatile boundInterfaceCC; };
    union { void* field_d0; void* volatile unkInterface_d0; void* volatile boundInterfaceD0; };
    union { void* field_d4; void* volatile unkInterface_d4; void* volatile boundInterfaceD4; };
    union { void* field_d8; void* volatile unkInterface_d8; void* volatile boundInterfaceD8; };
    union { unsigned char field_dc; volatile unsigned char unk_dc; };
    unsigned char pad_dd[0x3];
    union { int field_e0; volatile int unk_e0; volatile unsigned groundedWheelCount; };
    union { int field_e4; volatile int unk_e4; volatile unsigned placementMarkerE4; };
    union { float field_e8; volatile float unk_e8; };
    union { int field_ec; volatile int unk_ec; volatile unsigned placementMarkerEC; volatile float elapsedWithoutWheelContact; };
    union {
        struct { unsigned char field_f0; unsigned char pad_f1[0x13]; };
        volatile unsigned char unk_f0Byte;
        struct { unsigned char unk_f0[4]; void* volatile wheels[4]; };
    };
private:
    void PlaceSupportWheel(TrailerPlacementContext&, unsigned);
};

static_assert(offsetof(SuspensionTrailer, field_0) == 0x0);
static_assert(offsetof(SuspensionTrailer, field_8) == 0x8);
static_assert(offsetof(SuspensionTrailer, field_34) == 0x34);
static_assert(offsetof(SuspensionTrailer, field_44) == 0x44);
static_assert(offsetof(SuspensionTrailer, ownerInterface) == 0x48);
static_assert(offsetof(SuspensionTrailer, field_4c) == 0x4c);
static_assert(offsetof(SuspensionTrailer, field_90) == 0x90);
static_assert(offsetof(SuspensionTrailer, field_a4) == 0xa4);
static_assert(offsetof(SuspensionTrailer, field_b8) == 0xb8);
static_assert(offsetof(SuspensionTrailer, field_cc) == 0xcc);
static_assert(offsetof(SuspensionTrailer, field_d0) == 0xd0);
static_assert(offsetof(SuspensionTrailer, field_d4) == 0xd4);
static_assert(offsetof(SuspensionTrailer, field_d8) == 0xd8);
static_assert(offsetof(SuspensionTrailer, field_dc) == 0xdc);
static_assert(offsetof(SuspensionTrailer, field_e0) == 0xe0);
static_assert(offsetof(SuspensionTrailer, field_e4) == 0xe4);
static_assert(offsetof(SuspensionTrailer, field_e8) == 0xe8);
static_assert(offsetof(SuspensionTrailer, field_ec) == 0xec);
static_assert(offsetof(SuspensionTrailer, field_f0) == 0xf0);
static_assert(offsetof(SuspensionTrailer, unk_90Collection) == 0x90);
static_assert(offsetof(SuspensionTrailer, unk_a4Collection) == 0xa4);
static_assert(offsetof(SuspensionTrailer, unk_b8Collection) == 0xb8);
static_assert(offsetof(SuspensionTrailer, wheels) == 0xf4);
static_assert(offsetof(SuspensionTrailer, owner) == 0x34);
static_assert(offsetof(SuspensionTrailer, tireAttributes) == 0x90);
static_assert(offsetof(SuspensionTrailer, brakeAttributes) == 0xa4);
static_assert(offsetof(SuspensionTrailer, suspensionAttributes) == 0xb8);
static_assert(offsetof(SuspensionTrailer, rideHeightAttributes) == 0xc0);
static_assert(offsetof(SuspensionTrailer, groundedWheelCount) == 0xe0);
static_assert(offsetof(SuspensionTrailer, placementMarkerE4) == 0xe4);
static_assert(offsetof(SuspensionTrailer, placementMarkerEC) == 0xec);
static_assert(sizeof(SuspensionTrailer) == 0x104);

static_assert(offsetof(SuspensionTrailer, boundInterfaceCC) == 0xcc);
static_assert(offsetof(SuspensionTrailer, boundInterfaceD0) == 0xd0);
static_assert(offsetof(SuspensionTrailer, boundInterfaceD4) == 0xd4);
static_assert(offsetof(SuspensionTrailer, boundInterfaceD8) == 0xd8);

}  // namespace nfs::car
