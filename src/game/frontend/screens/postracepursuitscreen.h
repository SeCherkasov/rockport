#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/array_scroller.h"

namespace nfs::frontend {

// Factory size 0xe8. The second table belongs to the scroller view;
// its notification slot adjusts that view back to this complete owner.
struct __attribute__((may_alias)) PostRacePursuitScreen {
    BaseScreen base;
    ArrayScroller scroller;
    unsigned page;
    unsigned titleHash;

    static PostRacePursuitScreen* NFS_THISCALL Initialize(void* storage, void* setup);
    static void NFS_THISCALL Destroy(PostRacePursuitScreen* self);
    static void NFS_THISCALL RefreshContent(PostRacePursuitScreen* self);
    static void NFS_THISCALL SetupInfractions(PostRacePursuitScreen* self);
    static void NFS_THISCALL SetupMilestones(PostRacePursuitScreen* self);
    static void NFS_THISCALL SetupPursuit(PostRacePursuitScreen* self);
    static PostRacePursuitScreen* __attribute__((naked, noipa)) Create(void* setup);
    static PostRacePursuitScreen* __attribute__((naked, noipa)) NFS_THISCALL Delete(
        PostRacePursuitScreen* self, unsigned flags);
    static void __attribute__((naked, noipa)) NFS_THISCALL Notify(
        PostRacePursuitScreen* self, unsigned message, void* payload,
        unsigned third, unsigned fourth);
    static void __attribute__((naked, noipa)) NFS_THISCALL NotifyListener(
        void* view, unsigned message, void* payload, unsigned third, unsigned fourth);

private:
    struct Lifetime;
    struct Creation;
    struct MessageFrame;
    struct MilestoneFrame;
    struct PursuitFrame;
    static void ConstructStorage(void* payload);
    static void DestroyStorage(void* payload);
    static void ReleaseBase(void* payload);
    static PostRacePursuitScreen* CreateArguments(volatile unsigned* setup);
    static void CreateStorage(void* payload);
    static void ReleaseCreation(void* payload);
    static PostRacePursuitScreen* DeleteArguments(
        PostRacePursuitScreen* self, volatile unsigned* flags);
    static void NotifyArguments(PostRacePursuitScreen* self, volatile unsigned* packet);
    static void NotifyStorage(void* payload);
    static void ReleaseMessage(void* payload);
    static void BuildMilestones(void* payload);
    static void ReleaseMilestone(void* payload);
    static void BuildPursuit(void* payload);
    static void ReleasePursuit(void* payload);
    static void AddInfraction(PostRacePursuitScreen* self, unsigned mask, unsigned name);
    static void AppendDatum(ArrayScroller* list, void* datum);
    static void* MakeCounterRow(unsigned kind, unsigned key, unsigned valueAddress);
    static void __attribute__((naked, noipa)) CleanupAllocation(void*, unsigned, unsigned);
    static void* __attribute__((naked, noipa)) ConstructDatum(
        void* storage, unsigned kind, unsigned key, unsigned value,
        unsigned fourth, unsigned fifth);
};

static_assert(offsetof(PostRacePursuitScreen, base) == 0);
static_assert(offsetof(PostRacePursuitScreen, scroller) == 0x2c);
static_assert(offsetof(PostRacePursuitScreen, scroller.rows) == 0x34);
static_assert(offsetof(PostRacePursuitScreen, scroller.visibleCount) == 0x50);
static_assert(offsetof(PostRacePursuitScreen, scroller.scriptTable) == 0xc4);
static_assert(offsetof(PostRacePursuitScreen, page) == 0xe0);
static_assert(offsetof(PostRacePursuitScreen, titleHash) == 0xe4);
static_assert(sizeof(PostRacePursuitScreen) == 0xe8);

}  // namespace nfs::frontend
