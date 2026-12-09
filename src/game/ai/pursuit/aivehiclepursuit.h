#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/ai/vehicles/aivehiclepid.h"

namespace nfs::ai {

struct AITarget;

// AIVehiclePursuit, as its methods read it: the AIVehiclePid (0x758 bytes),
// the IPursuitAI part at +0x758 and the words its constructor 0x0043B1C0
// sets after it. Methods of the IPursuitAI part are entered with `this` at
// +0x758. The size is not known (the class is only built as a part of its
// heirs); the struct runs to the end of the last word its constructor
// writes. Offsets written with two types stay At<> in the bodies.
// The fields at +0x788 are from the bodies at 0x00432370, found through the
// tables its constructor stores.
struct AIVehiclePursuit {
    // Native 410D60: subject actualS4, STD1/RET4; role pointer high24 + AL flag.
    static unsigned NFS_STDCALL SubjectHasPursuitRole(void* subject)
        __attribute__((noipa, force_align_arg_pointer));
    static AIVehiclePursuit* NFS_THISCALL Delete(AIVehiclePursuit* self, unsigned flags)
        __attribute__((naked, noipa));
    static void NFS_THISCALL Destroy(AIVehiclePursuit* self);
    void ResetRuntimeState();
    static void NFS_THISCALL ResetRuntimeStateNative(AIVehiclePursuit* self)
        __attribute__((force_align_arg_pointer));
    ::nfs::ai::AIVehiclePid base;
    unsigned field_758;
    unsigned char pad_75c[0x4];
    union { unsigned char field_760; volatile unsigned char sirenEligible; };
    unsigned char field_761;
    unsigned char field_762;
    unsigned char field_763;
    union { int field_764; volatile int sirenState; };
    union { unsigned char field_768; volatile unsigned char sirenFresh; };
    unsigned char pad_769[0x3];
    volatile int sirenCooldownStamp;
    volatile int sirenPhaseStamp;
    volatile int sirenSpeechStamp;
    union { unsigned char field_778; volatile unsigned char sirenSpeechEnabled; };
    unsigned char field_779;
    unsigned char field_77a;
    unsigned char pad_77b[0x1];
    unsigned field_77c;
    unsigned field_780;
    unsigned field_784;
    union {
        unsigned inPositionOffset[3];
        struct { unsigned char field_788; unsigned char pad_789[0xb]; };
    };
    union { unsigned field_794; volatile unsigned inPositionGoalKey; };
    float field_798;
    unsigned char pad_79c[0x4];
    union { unsigned field_7a0; volatile unsigned supportGoalKey; };

    // Retains the original elapsed-word cell across update callbacks.
    static void NFS_THISCALL Update(AIVehiclePursuit*, unsigned elapsedWord)
        __attribute__((naked, noipa));
    void UpdateSiren();
    void StartPursuit(AITarget* subject, void* vehicle);
    void EndPursuit();
    // The IPursuitAI address point is the published table word at +0x758.
    static void NFS_THISCALL MarkWithinEngagementRadius(unsigned* pursuitTable);
    static void NFS_THISCALL SetInPursuitEntry(unsigned*, unsigned)
        __attribute__((naked, noipa));
    static void NFS_THISCALL SetBreakerEntry(unsigned*, unsigned)
        __attribute__((naked, noipa));
    AITarget* GetPursuitTarget();
    AITarget* GetPursuitRequest();
    void StartPatrol();
    static void NFS_THISCALL StartFleeEntry(void* pursuit)
        __attribute__((naked, noipa));
    void StartRoadBlock();
    void RunInPositionGoal();
    unsigned char TryStartSupportGoal();
    void SetInPositionGoal(const unsigned* goal);

private:
    struct Destruction;
    static void RunDestruction(void*);
    static void UnwindDestruction(void*);
    static AIVehiclePursuit* DeleteIncoming(AIVehiclePursuit*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    void PublishDestructionTables(unsigned char* part);
    void SetPursuitEnabled(unsigned enabled);
    void ClearPursuitTarget();
    void DisablePursuitState();
    static void StartFleeIncoming(void* pursuit, volatile unsigned* goalHome)
        __attribute__((noipa, force_align_arg_pointer));
    unsigned SelectFleeGoal(volatile unsigned& goalHome);
    void ReplaceFleeGoal(unsigned goal, volatile unsigned& goalHome);
    unsigned SelectRoadBlockGoal();
    friend struct PursuitActivationEntry;
    void StartPursuitArguments(volatile unsigned* arguments);
    void EnablePursuitState();
    void BindPursuitTarget(const volatile unsigned* arguments);
    void RefreshPursuitSegment();
    void SelectPursuitGoal(volatile unsigned& subjectOrGoal);
    static void UpdateArgument(AIVehiclePursuit*, const volatile unsigned& elapsedWord)
        __attribute__((noipa, force_align_arg_pointer));
    void StepVehicle(unsigned elapsedWord);
    struct ClockOffer;
    bool AdvancePursuitClock(const volatile unsigned& elapsedWord, ClockOffer& offer);
    void OfferCurrentTarget(ClockOffer& offer);
    void ResetPursuitClocks();
    struct SirenFrame;
    void CaptureSirenFrame(SirenFrame& frame);
    bool IsRegisteredSirenOwner();
    void AdvanceSirenDistraction(SirenFrame& frame);
    void ApplySirenVehicleGate(SirenFrame& frame);
    void AdvanceSirenSchedule(SirenFrame& frame);
    void AdvanceSirenSpeech(SirenFrame& frame, bool intense);
    void AdvanceSirenQuiet(SirenFrame& frame);
};

static_assert(offsetof(AIVehiclePursuit, field_758) == 0x758);
static_assert(offsetof(AIVehiclePursuit, field_760) == 0x760);
static_assert(offsetof(AIVehiclePursuit, field_761) == 0x761);
static_assert(offsetof(AIVehiclePursuit, field_762) == 0x762);
static_assert(offsetof(AIVehiclePursuit, field_763) == 0x763);
static_assert(offsetof(AIVehiclePursuit, field_764) == 0x764);
static_assert(offsetof(AIVehiclePursuit, field_768) == 0x768);
static_assert(offsetof(AIVehiclePursuit, sirenCooldownStamp) == 0x76c);
static_assert(offsetof(AIVehiclePursuit, sirenPhaseStamp) == 0x770);
static_assert(offsetof(AIVehiclePursuit, sirenSpeechStamp) == 0x774);
static_assert(offsetof(AIVehiclePursuit, field_778) == 0x778);
static_assert(offsetof(AIVehiclePursuit, field_779) == 0x779);
static_assert(offsetof(AIVehiclePursuit, field_77a) == 0x77a);
static_assert(offsetof(AIVehiclePursuit, field_77c) == 0x77c);
static_assert(offsetof(AIVehiclePursuit, field_780) == 0x780);
static_assert(offsetof(AIVehiclePursuit, field_784) == 0x784);
static_assert(offsetof(AIVehiclePursuit, field_788) == 0x788);
static_assert(offsetof(AIVehiclePursuit, field_794) == 0x794);
static_assert(offsetof(AIVehiclePursuit, field_798) == 0x798);
static_assert(offsetof(AIVehiclePursuit, field_7a0) == 0x7a0);

}  // namespace nfs::ai
