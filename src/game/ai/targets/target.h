#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai {

// Three raw words are also read as floats by the tracking calculation.
union __attribute__((may_alias)) TargetVector {
    float components[3];
    volatile unsigned words[3];
};

// The deleting vtable entry returns this 0x40-byte extent to FastMem.
struct __attribute__((may_alias)) AITarget {
    volatile unsigned table;
    void* volatile next;
    void* volatile previous;
    void* volatile seeker;
    TargetVector position;
    void* volatile vehicle;
    TargetVector velocity;
    volatile unsigned char active;
    unsigned char unknown2d[3];
    TargetVector direction;
    union { volatile float distance; volatile unsigned distanceBits; };

    // Initializes borrowed storage.
    static AITarget* NFS_THISCALL Initialize(AITarget* self, void* seeker);
    void* Unlink();
    static void* NFS_THISCALL UnlinkEntry(AITarget* self);
    static AITarget* NFS_THISCALL DeleteEntry(AITarget*, unsigned)
        __attribute__((naked, noipa));
    void Clear();
    long double GetSpeed() const;
    const float* GetLinearVelocity() const;
    void Track();
    static void TrackAll();
    static void TrackFor(void* vehicle);
    static void UnregisterVehicle(void* vehicle);
    static void RegisterVehicle(void* vehicle);
    void AcquireVehicle(void* vehicle);
    void AcquirePoint(const unsigned* point);
    void AcquireMovingPoint(const unsigned* point, const unsigned* velocity);

private:
    struct Initialization;
    static AITarget* DeleteIncoming(AITarget*, const volatile unsigned char*)
        __attribute__((force_align_arg_pointer, noipa));
    friend struct TargetEntries;
    static unsigned PrepareVehicleRegistration();
    static void PublishRegisteredVehicle(void* vehicle, unsigned count);
    static void RemoveRegisteredVehicle(void* vehicle);
    static void RetireVehicleTargets(void* vehicle);
    static void TrackForArgument(void* const& vehicle);
    void AcquireVehicleArgument(void* const& vehicle);
    void AcquirePointArgument(const unsigned* const& point);
    void AcquireMovingPointArguments(const unsigned* const& point,
                                    const unsigned* const& velocity);
    void UpdateTrackedVehicle();
    void UpdateSeekerDistance();
};

static_assert(sizeof(TargetVector) == 12);
static_assert(offsetof(AITarget, table) == 0);
static_assert(offsetof(AITarget, next) == 4);
static_assert(offsetof(AITarget, previous) == 8);
static_assert(offsetof(AITarget, seeker) == 0xc);
static_assert(offsetof(AITarget, position) == 0x10);
static_assert(offsetof(AITarget, vehicle) == 0x1c);
static_assert(offsetof(AITarget, velocity) == 0x20);
static_assert(offsetof(AITarget, active) == 0x2c);
static_assert(offsetof(AITarget, direction) == 0x30);
static_assert(offsetof(AITarget, distance) == 0x3c);
static_assert(sizeof(AITarget) == 0x40);

}  // namespace nfs::ai
