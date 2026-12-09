#pragma once
#include "game/ai/racing/acceleration_potential.h"
#include "game/ai/racing/race_speed_policy.h"

#include "core/original.h"

#include <cstddef>

namespace nfs::world { struct WRoadNav; }

namespace nfs::ai {

// AIActionRace, as its methods read it. Offsets and types are from the
// bodies at 0x004076B0, 0x00407790, 0x00407BE0, 0x00414960, 0x00414B30,
// 0x00422080, 0x00428450, 0x00428720, 0x0042EDE0, 0x0042EF90; the size is not proven,
// so it is not asserted.
// These views borrow the physical incoming words; callbacks may change them.
struct __attribute__((may_alias)) RaceNavigationArguments {
    unsigned reachWord;
    const float* heading;
};
struct __attribute__((may_alias)) RaceSpeedTrapArguments {
    float speed;
    float lead;
    float timeLimit;
    unsigned forceWord;
};
struct AIActionRace {
    static AIActionRace* NFS_THISCALL Delete(AIActionRace* self, unsigned flags)
        __attribute__((naked, noipa));
    void* Destroy();
    static void* NFS_THISCALL DestroyEntry(AIActionRace*);
    unsigned char CanBeAttempted();
    void BeginAction();
    void FinishAction();
    void Update(const volatile float& elapsed);
    float UpdateNavigation(const volatile RaceNavigationArguments& arguments);
    unsigned char CheckSpeedTraps(const volatile RaceSpeedTrapArguments& arguments);
    void ComputePotentials();
    void CheckOffPath();
    bool OnOffPathMessage(unsigned key);
    long double GetPotentialNos(volatile RaceNosArguments& arguments);
    long double GetPotentialAcceleration(volatile RaceAccelerationArguments& arguments);
    long double GetPotentialSpeed(volatile RaceSpeedArguments& arguments);

    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x24];
    void* field_30;
    unsigned char pad_34[0x8];
    void* field_3c;
    void* field_40;
    unsigned char pad_44[0x4];
    void* field_48;
    void* field_4c;
    void* field_50;
    void* field_54;
    union { float openingMeasure; float speedLimit; };
    union { unsigned field_5c; float potentialSpeed; };
    union { unsigned field_60; unsigned driveSpeedWord; };
    union { unsigned char field_64; unsigned char engagedWithOpponent; };
    union { unsigned char field_65; unsigned char headOnRamGoal; };
    union { unsigned char field_66; unsigned char fleePursuitGoal; };
    union { unsigned char field_67; unsigned char turningAround; };
    unsigned field_68;
    unsigned field_6c;
    unsigned field_70;
    void* field_74;
    union { unsigned unk_78; float lastAcceleration; };
    union { float measuredValue; float lastSpeed; };
    union {
        unsigned char unk_80[0x24];
        struct {
            float speedCatchup;
            float gripCatchup;
            float accelerationCatchup;
            float nosRange;
            float nosRatio;
            float nosCapacity;
            float minimumGrip;
            float maximumGrip;
            float maximumSpeed;
        };
    };
    union { unsigned unk_a4; float unstageTime; };
    union { unsigned unk_a8; float nosTime; };
    union { void* field_ac; void* physicsTask; };

private:
    struct Destruction;
    static void RunDestruction(void*);
    static void UnwindDestruction(void*);
    static AIActionRace* DeleteIncoming(AIActionRace*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    struct OffPathProbe;
    bool ReadOffPath(OffPathProbe&);
    void ConfigureOffPath(OffPathProbe&);
    bool TestOffPathLocation(OffPathProbe&);
    void RecoverOffPath(OffPathProbe&);
    static void ProbeOffPath(void*);
    static void ReleaseOffPath(void*);
    struct PotentialFrame;
    void ReadPotentialRamps(PotentialFrame& frame);
    void ReadPotentialGrip(PotentialFrame& frame);
    void ReadPotentialNos(PotentialFrame& frame);
    void ReadPotentialSpeed(PotentialFrame& frame);
    struct RuntimeFrame;
    void ReadFrame(RuntimeFrame& frame);
    void SelectPath(RuntimeFrame& frame);
    void SelectPursuitPath(RuntimeFrame& frame);
    void SelectRacePath(RuntimeFrame& frame);
    void ReadLookAhead(RuntimeFrame& frame);
    void EvaluateDrive(RuntimeFrame& frame);
    void PublishDrive(RuntimeFrame& frame, const volatile float& elapsed);
    struct ReadinessProbe;
    static void TestNavigation(void* payload);
    static void ReleaseNavigation(void* payload);
    static void SeatNavigator(world::WRoadNav*, void* subject, float* heading);
    static void DiscardReadback(void* subject);
    static unsigned char CaptureOpeningMeasure(AIActionRace* action);
    void PrepareVehicle();
    void ClassifyGoal();
    void EnrollPhysicsTask();
};

static_assert(offsetof(AIActionRace, field_0) == 0x0);
static_assert(offsetof(AIActionRace, field_8) == 0x8);
static_assert(offsetof(AIActionRace, field_30) == 0x30);
static_assert(offsetof(AIActionRace, field_3c) == 0x3c);
static_assert(offsetof(AIActionRace, field_40) == 0x40);
static_assert(offsetof(AIActionRace, field_48) == 0x48);
static_assert(offsetof(AIActionRace, field_4c) == 0x4c);
static_assert(offsetof(AIActionRace, field_50) == 0x50);
static_assert(offsetof(AIActionRace, field_54) == 0x54);
static_assert(offsetof(AIActionRace, field_5c) == 0x5c);
static_assert(offsetof(AIActionRace, field_60) == 0x60);
static_assert(offsetof(AIActionRace, field_64) == 0x64);
static_assert(offsetof(AIActionRace, field_65) == 0x65);
static_assert(offsetof(AIActionRace, field_66) == 0x66);
static_assert(offsetof(AIActionRace, field_67) == 0x67);
static_assert(offsetof(AIActionRace, field_68) == 0x68);
static_assert(offsetof(AIActionRace, field_6c) == 0x6c);
static_assert(offsetof(AIActionRace, field_70) == 0x70);
static_assert(offsetof(AIActionRace, field_74) == 0x74);
static_assert(offsetof(AIActionRace, openingMeasure) == 0x58);
static_assert(offsetof(AIActionRace, unk_78) == 0x78);
static_assert(offsetof(AIActionRace, measuredValue) == 0x7c);
static_assert(offsetof(AIActionRace, speedCatchup) == 0x80);
static_assert(offsetof(AIActionRace, gripCatchup) == 0x84);
static_assert(offsetof(AIActionRace, accelerationCatchup) == 0x88);
static_assert(offsetof(AIActionRace, nosRange) == 0x8c);
static_assert(offsetof(AIActionRace, nosRatio) == 0x90);
static_assert(offsetof(AIActionRace, nosCapacity) == 0x94);
static_assert(offsetof(AIActionRace, minimumGrip) == 0x98);
static_assert(offsetof(AIActionRace, maximumGrip) == 0x9c);
static_assert(offsetof(AIActionRace, maximumSpeed) == 0xa0);
static_assert(sizeof(RaceNosArguments) == 12);
static_assert(sizeof(RaceAccelerationArguments) == 16);
static_assert(sizeof(RaceSpeedArguments) == 12);
static_assert(offsetof(AIActionRace, unk_a4) == 0xa4);
static_assert(offsetof(AIActionRace, unk_a8) == 0xa8);
static_assert(offsetof(AIActionRace, field_ac) == 0xac);

}  // namespace nfs::ai
