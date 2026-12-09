#pragma once

#include <cstddef>
#include "game/ai/pursuit/aivehiclepursuit.h"

namespace nfs::ai {

// AIVehicleCopCar, as its methods read it: the AIVehiclePursuit (0x7A4
// bytes) and two words after it. Methods of the IPursuitAI part are entered
// with `this` at +0x758. The size is the allocator operand of the factory.
struct AIVehicleCopCar {
    ::nfs::ai::AIVehiclePursuit base;
    union { float field_7a4; volatile unsigned initialSteeringWord; };
    union { unsigned char field_7a8; volatile unsigned char hasPursuitPosition; };
    unsigned char pad_7a9[0x3];

    static AIVehicleCopCar* NFS_THISCALL Construct(AIVehicleCopCar*, void* owner);
    static AIVehicleCopCar* Create(void* owner);
    static void* NFS_THISCALL ScalarDelete(void* self, unsigned flags);
    void Destroy();
    void* Delete(const volatile unsigned& flags);

    unsigned char NFS_THISCALL IsTethered(void* target);
    unsigned char CanSee(void* target);
    unsigned char NFS_THISCALL ConsiderPursuit(void* vehicle);
    void WatchForPerpetrators();
    void NFS_THISCALL Update(unsigned elapsedWord);

private:
    friend struct CopCarLifecycleEntry;
    struct Creation;
    void InstallCopCarTables();
    void InitializeCopCarState();
    static void BuildAllocatedCopCar(void*);
    static void ReleaseFailedCopCar(void*);
    friend struct CopCarEntries;
    friend struct CopCarUpdateEntry;
    struct Visibility;
    struct PursuitCandidate;
    unsigned char IsTetheredArgument(void* const volatile& target);
    bool IsTrailingTarget();
    bool ObserveVisibilityTarget(Visibility& sight);
    void SnapshotVisibilityGeometry(Visibility& sight);
    bool IsVisibilityBlocked(Visibility& sight);
    bool ProbeVisibility(Visibility& sight);
    unsigned char ConsiderPursuitArgument(void* const volatile& vehicle);
    bool HasPursuitEvidence(PursuitCandidate& candidate);
    static void RunPursuitCandidate(void* payload);
    static void UnwindPursuitCandidate(void* payload);
    bool WatchPrimaryVehicles();
    void WatchSecondaryVehicles();
    void UpdateArgument(const volatile unsigned& elapsedWord);
    void UpdateGrounding();
    void PlaceOnGround();
    void UpdateCollisionProbe();
    void StepAttachments(unsigned elapsedWord);
};

static_assert(offsetof(AIVehicleCopCar, field_7a4) == 0x7a4);
static_assert(offsetof(AIVehicleCopCar, field_7a8) == 0x7a8);
static_assert(sizeof(AIVehicleCopCar) == 0x7ac);

}  // namespace nfs::ai
