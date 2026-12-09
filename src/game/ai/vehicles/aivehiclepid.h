#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/controllers/pid_error.h"
#include "game/ai/controllers/simple_adaptive_pid.h"

namespace nfs::ai {

// The steering controller adds the three mixed steering terms to the accepted
// adaptive-controller prefix. Allocation at 43AEB9 is exactly 0xB8 bytes.
struct __attribute__((may_alias)) SteeringPidController {
    AdaptivePidController controller;
    unsigned mixedSteeringWords[3];

    void Initialize(void* owner, unsigned durationWord);
    void Destroy();
    static void NFS_THISCALL DestroyEntry(SteeringPidController*)
        __attribute__((force_align_arg_pointer));
    static SteeringPidController* NFS_THISCALL DeleteEntry(
        SteeringPidController*, unsigned) __attribute__((naked, noipa));

private:
    static SteeringPidController* DeleteIncoming(
        SteeringPidController*, const volatile unsigned char*)
        __attribute__((force_align_arg_pointer, noipa));
};
static_assert(offsetof(SteeringPidController, mixedSteeringWords) == 0xac);
static_assert(sizeof(SteeringPidController) == 0xb8);

struct AIVehiclePid;
struct PidVehicleConstructionEntry {
    __attribute__((noipa)) static AIVehiclePid* Build(AIVehiclePid*, volatile unsigned*);
};

// The proven 0x758-byte prefix constructed as part of pursuit vehicles.
// Owned controller fields retain their previous aliases for accepted drivers.
struct AIVehiclePid {
    // 43ADA0: this + owner/interval/phase/mode, full self in EAX, RET16.
    static AIVehiclePid* NFS_THISCALL Construct(AIVehiclePid*, void* owner,
        unsigned intervalWord, unsigned phaseWord, unsigned mode);
    // 432060: destroys the five PID resources, then the AIVehicle base.
    static void NFS_THISCALL DestroyEntry(AIVehiclePid*);
    void Destroy();
    static AIVehiclePid* NFS_THISCALL Delete(AIVehiclePid* self, unsigned flags);
    void NFS_THISCALL Reset();
    void NFS_THISCALL UpdatePedals(unsigned stepWord);
    void NFS_THISCALL UpdateSteering(unsigned stepWord);

private:
    friend struct PidVehicleConstructionEntry;
    struct Destruction;
    static void RunDestruction(void*);
    static void UnwindDestruction(void*);
    static void ReleaseErrorHistory(PidError*);
    void ReleaseControllers();
    void InstallDestructionTables();
    struct Construction;
    AIVehiclePid* Initialize(volatile unsigned* arguments);
    static void BuildControllers(void*);
    static void ReleasePendingController(void*);
    static void UnwindConstruction(void*);
    static void* AllocateController(Construction&, unsigned size, int credit);
    void InstallPidTables();
    void CreateErrorHistories(Construction&);
    void CreateAdaptiveControllers(Construction&);
    void ConfigureLongitudinalController();
    void ConfigureSteeringController();
    void SelectInitialSteeringState(void* owner, volatile unsigned* arguments);
    friend struct PidPedalsEntry;
    friend struct PidSteeringEntry;
    struct Steering;
    void UpdatePedalsArgument(volatile unsigned& step);
    void UpdateSteeringArgument(volatile unsigned& step);
    bool GatherSteering(Steering& operation);
    void GatherSteeringAxes(Steering& operation);
    void RecordSteeringAngles(Steering& operation, volatile unsigned& step);
    void MixSteeringErrors(Steering& operation);
    void RecordSteeringSpan(Steering& operation, volatile unsigned& step);
    void RetuneSteering(Steering& operation, volatile unsigned& step);
    void PublishSteering(Steering& operation, volatile unsigned& step);

public:
    ::nfs::ai::AIVehicle base;
    union { void* field_73c; PidError* volatile headingError; };
    union { void* field_740; PidError* volatile courseError; };
    union { void* field_744; PidError* volatile pedalError; };
    union { void* field_748; SteeringPidController* volatile steeringController; };
    union { void* field_74c; SimpleAdaptivePidController* volatile longitudinalController; };
    union {
        unsigned char pad_750[0x8];
        struct { volatile unsigned pedalDemandWord; volatile unsigned previousTargetWord; };
    };
};

static_assert(offsetof(AIVehiclePid, field_73c) == 0x73c);
static_assert(offsetof(AIVehiclePid, field_740) == 0x740);
static_assert(offsetof(AIVehiclePid, field_744) == 0x744);
static_assert(offsetof(AIVehiclePid, field_748) == 0x748);
static_assert(offsetof(AIVehiclePid, field_74c) == 0x74c);

static_assert(offsetof(AIVehiclePid, headingError) == 0x73c);
static_assert(offsetof(AIVehiclePid, courseError) == 0x740);
static_assert(offsetof(AIVehiclePid, pedalError) == 0x744);
static_assert(offsetof(AIVehiclePid, steeringController) == 0x748);
static_assert(offsetof(AIVehiclePid, longitudinalController) == 0x74c);
static_assert(offsetof(AIVehiclePid, pedalDemandWord) == 0x750);
static_assert(offsetof(AIVehiclePid, previousTargetWord) == 0x754);
static_assert(sizeof(AIVehiclePid) == 0x758);

}  // namespace nfs::ai
