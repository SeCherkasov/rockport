#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::ai {
struct HeliPursuitServices;
namespace heli { struct StraightFrame; struct SkidFrame; struct Collision; }
// Native 420EC0/421010 establish the complete A8-byte allocation. The
// listener is a secondary interface at +48; 4210B0 is relative to it.
struct __attribute__((may_alias)) AIActionHeliPursuit {
#if defined(__x86_64__)
    const void* volatile table;
#else
    volatile unsigned table;
#endif
    unsigned char unknown04[4];
#if defined(__x86_64__)
    const void* volatile secondaryTable;
#else
    volatile unsigned secondaryTable;
#endif
    unsigned char unknown0c[0x3c];
#if defined(__x86_64__)
    const void* volatile listenerTable;
#else
    volatile unsigned listenerTable;
#endif
    void* volatile driver;
    void* volatile vehicle;
    void* volatile target;
    void* volatile camera;
    void* volatile rigidBody;
    volatile float elapsed;
    volatile float maneuverTime;
    volatile float lastReportedTime;
    volatile unsigned char reported;
    unsigned char unknown6d[3];
    volatile float searchPhase;
    float searchDestination[3];
    void* volatile tracked;
    float position[3];
    float swing[3];
    volatile unsigned collisionCount;
    volatile float trackedSpeed;
    volatile unsigned mode;

#if defined(__x86_64__)
    const HeliPursuitServices* services;
#endif

    static AIActionHeliPursuit* Construct(void*, void* const*, unsigned);
    static void* Create(const unsigned& ownerWord);
    void* Delete(const unsigned& flags);
    void InitializeLayout();
    static int NFS_THISCALL ResetTimers(AIActionHeliPursuit*, int);
    static bool NFS_THISCALL ElapsedExceedsLimit(const AIActionHeliPursuit*)
        __attribute__((force_align_arg_pointer));
    void BindOwner(void* const*);
    void Destroy();
    void ReleaseBase();
    void OnCollision(void* const& eventCell);
    bool IsActiveCollisionParty(unsigned key);
    void RememberPerpPosition();
    void Update(const float& step);
    void AdvanceTimers(const float& step);
    void CacheTrackedState();
    void SelectPursuitMode();
    void DispatchPursuit();
    void SetNextSearchDestination();
    void SearchForPerp();
    void StraightLinePursuit();
    void ReadStraightTarget(heli::StraightFrame&);
    void ChooseStraightAim(heli::StraightFrame&);
    void FollowStraightAim(heli::StraightFrame&);
    void SkidHitPursuit();
    void ReadSkidTarget(heli::SkidFrame&);
    void ChooseSkidAim(heli::SkidFrame&);
    void FollowSkidAim(heli::SkidFrame&);
    void FinishSkidManeuver(const heli::SkidFrame&);
};
#if !defined(__x86_64__)
static_assert(sizeof(AIActionHeliPursuit) == 0xa8);
static_assert(offsetof(AIActionHeliPursuit, secondaryTable) == 8);
static_assert(offsetof(AIActionHeliPursuit, listenerTable) == 0x48);
static_assert(offsetof(AIActionHeliPursuit, driver) == 0x4c);
static_assert(offsetof(AIActionHeliPursuit, vehicle) == 0x50);
static_assert(offsetof(AIActionHeliPursuit, target) == 0x54);
static_assert(offsetof(AIActionHeliPursuit, camera) == 0x58);
static_assert(offsetof(AIActionHeliPursuit, rigidBody) == 0x5c);
static_assert(offsetof(AIActionHeliPursuit, elapsed) == 0x60);
static_assert(offsetof(AIActionHeliPursuit, maneuverTime) == 0x64);
static_assert(offsetof(AIActionHeliPursuit, lastReportedTime) == 0x68);
static_assert(offsetof(AIActionHeliPursuit, reported) == 0x6c);
static_assert(offsetof(AIActionHeliPursuit, searchPhase) == 0x70);
static_assert(offsetof(AIActionHeliPursuit, searchDestination) == 0x74);
static_assert(offsetof(AIActionHeliPursuit, tracked) == 0x80);
static_assert(offsetof(AIActionHeliPursuit, position) == 0x84);
static_assert(offsetof(AIActionHeliPursuit, swing) == 0x90);
static_assert(offsetof(AIActionHeliPursuit, collisionCount) == 0x9c);
static_assert(offsetof(AIActionHeliPursuit, trackedSpeed) == 0xa0);
static_assert(offsetof(AIActionHeliPursuit, mode) == 0xa4);
#endif
}  // namespace nfs::ai
