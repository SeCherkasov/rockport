#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::attrib { struct CollectionHandle; }

namespace nfs::car {

// DrawVehicle::Part, as its methods read it. Offsets are from the bodies at
// 0x006937C0, 0x006A39A0. The own constructor and pooled deleter establish
// the 0xC4 extent; the shared model base ends at +0x94.
// Further fields are from the bodies at 0x006B0300, 0x006935A0, 0x006938D0.
struct IModel;
struct DrawVehiclePartEntries;
struct DrawVehicleTriggerEntries;

struct __attribute__((may_alias)) DrawVehicle_Part {
    struct TriggerInterface;
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x4];
    unsigned char field_10;
    unsigned char pad_11[0x1b];
    unsigned field_2c;
    unsigned char pad_30[0x4];
    union { unsigned field_34; void* attachedVtable; };
    unsigned char pad_38[0x4];
    union { void* field_3c; void* triggerOwner; };
    unsigned field_40;
    unsigned char pad_44[0x20];
    union { float field_64; float simulationValue; };
    union { unsigned char field_68; unsigned char simulationKind; };
    unsigned char pad_69[0x2b];
    unsigned registrationTable;
    union { void* field_98; void* registrationOwner; };
    unsigned char pad_9c[0x4];
    union { void* field_a0; void* pooledRecord; };
    unsigned char field_a4;
    unsigned char pad_a5[0x7];
    union { void* field_ac; void* simulationHolder; };
    unsigned char pad_b0[0x8];
    union { unsigned char field_b8; unsigned char resourceFlag; unsigned char simulationTimerEnabled; };
    unsigned char pad_b9[0x3];
    union { unsigned field_bc; float simulationElapsed; };
    union { unsigned field_c0; unsigned simulationOwnerWord; };

    static DrawVehicle_Part* NFS_THISCALL ConstructEntry(DrawVehicle_Part*,
        void* owner, void* world, void* entry, void* collection, unsigned key);
    static attrib::CollectionHandle* NFS_THISCALL AttributesEntry(IModel*)
        __attribute__((naked, noipa));
    void Destroy();
    static void NFS_THISCALL DestroyEntry(DrawVehicle_Part*);
    static DrawVehicle_Part* NFS_THISCALL DeleteEntry(DrawVehicle_Part*, unsigned);
    static void* NFS_THISCALL DeleteFromTasks(void*, unsigned);
    static void* NFS_THISCALL DeleteFromAttachments(void*, unsigned);
    static void* NFS_THISCALL DeleteFromModel(void*, unsigned);
    static void* NFS_THISCALL DeleteFromEnrollment(void*, unsigned);
    static void* NFS_THISCALL DeleteFromPartInterface(void*, unsigned);
    void TickSimulation(float step);
    static void NFS_THISCALL TickSimulationEntry(void* attachedInterface, float step);
    unsigned ApplySimulationParameters(void* source);
    static unsigned NFS_THISCALL ApplySimulationParametersEntry(DrawVehicle_Part*, void*);

    void BeginSimulation();
    static void NFS_THISCALL BeginSimulationEntry(DrawVehicle_Part*);

    void UpdateTrigger(void* argument);
    static void NFS_THISCALL UpdateTriggerEntry(DrawVehicle_Part*, void*);

    void ReleaseResources();
    static void NFS_THISCALL ReleaseEntry(DrawVehicle_Part*);

private:
    friend struct DrawVehiclePartEntries;
    friend struct DrawVehicleTriggerEntries;
    friend struct DrawVehiclePartLifetimeEntries;
    friend struct DrawVehiclePartTickEntries;
    void TickSimulationIncoming(volatile unsigned* step);
    bool ReadSimulationLimit(float& limit);
    void AccumulateSimulationStep(volatile unsigned* step);
    bool SimulationLimitExceeded(const float& limit);
    struct Lifetime;
    void InstallLifetimeTables();
    void InitializePartRegistration();
    void UnlinkPartRegistration(volatile int& credit);
    void ResetSimulationState();
    struct SimulationDescription;
    struct SimulationStart;
    void DisableSimulationTrigger();
    void GatherSimulationDescription(SimulationDescription&);
    void InitializeSimulationResourceFlag();
    void BuildSimulationHandle();
    struct TriggerOffset;
    bool ReadTriggerOffset(TriggerOffset&);
    void CreateTriggerIncoming(volatile unsigned*, const TriggerOffset&);
    void MoveTriggerIncoming(void*, volatile unsigned*, const TriggerOffset&);
    void UpdateTriggerIncoming(volatile unsigned*);
    void ReleasePooledRecord();
    void ClearResourceFlag();
    void ReleaseBoundResource();
};

static_assert(offsetof(DrawVehicle_Part, field_0) == 0x0);
static_assert(offsetof(DrawVehicle_Part, field_8) == 0x8);
static_assert(offsetof(DrawVehicle_Part, field_10) == 0x10);
static_assert(offsetof(DrawVehicle_Part, field_2c) == 0x2c);
static_assert(offsetof(DrawVehicle_Part, field_34) == 0x34);
static_assert(offsetof(DrawVehicle_Part, field_3c) == 0x3c);
static_assert(offsetof(DrawVehicle_Part, field_40) == 0x40);
static_assert(offsetof(DrawVehicle_Part, field_64) == 0x64);
static_assert(offsetof(DrawVehicle_Part, field_68) == 0x68);
static_assert(offsetof(DrawVehicle_Part, field_98) == 0x98);
static_assert(offsetof(DrawVehicle_Part, field_a0) == 0xa0);
static_assert(offsetof(DrawVehicle_Part, field_a4) == 0xa4);
static_assert(offsetof(DrawVehicle_Part, field_ac) == 0xac);
static_assert(offsetof(DrawVehicle_Part, field_b8) == 0xb8);
static_assert(offsetof(DrawVehicle_Part, field_bc) == 0xbc);
static_assert(offsetof(DrawVehicle_Part, field_c0) == 0xc0);
static_assert(offsetof(DrawVehicle_Part, attachedVtable) == 0x34);
static_assert(offsetof(DrawVehicle_Part, triggerOwner) == 0x3c);
static_assert(offsetof(DrawVehicle_Part, pooledRecord) == 0xa0);
static_assert(offsetof(DrawVehicle_Part, resourceFlag) == 0xb8);
static_assert(offsetof(DrawVehicle_Part, simulationHolder) == 0xac);
static_assert(offsetof(DrawVehicle_Part, simulationOwnerWord) == 0xc0);

}  // namespace nfs::car

static_assert(sizeof(nfs::car::DrawVehicle_Part) == 0xc4);
static_assert(offsetof(nfs::car::DrawVehicle_Part, registrationTable) == 0x94);
static_assert(offsetof(nfs::car::DrawVehicle_Part, registrationOwner) == 0x98);
static_assert(offsetof(nfs::car::DrawVehicle_Part, simulationValue) == 0x64);
static_assert(offsetof(nfs::car::DrawVehicle_Part, simulationKind) == 0x68);
static_assert(offsetof(nfs::car::DrawVehicle_Part, simulationTimerEnabled) == 0xb8);
static_assert(offsetof(nfs::car::DrawVehicle_Part, simulationElapsed) == 0xbc);
