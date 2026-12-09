#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"

namespace nfs::race { struct RaceParameters; }
namespace nfs::frontend {

struct __attribute__((may_alias)) TrackSelectionRow {
    TrackSelectionRow* next;
    TrackSelectionRow* previous;
    ::nfs::race::RaceParameters* race;
    unsigned char locked;
    unsigned char unk_0d[3];
    int group;
};
struct __attribute__((may_alias)) TrackSelectionRing {
    TrackSelectionRow* first;
    TrackSelectionRow* last;
};
// Table 0x8B7E2C and factory 0x570B40 prove this complete 0x114-byte screen.
// Larger derived views also reuse the fields through +0x10c.
struct __attribute__((may_alias)) TrackSelectionScreen {
    BaseScreen base;
    UITrackMapStreamer map;
    TrackSelectionRing tracks;
    TrackSelectionRow* selected;
    ::nfs::race::RaceParameters* selectedRace;
    void* mapWidget;
    unsigned unk_110;

    TrackSelectionScreen* Initialize(void* setup);
    void Destroy();
    TrackSelectionScreen* Delete(const volatile unsigned& flags);
    static TrackSelectionScreen* Create(void* const volatile& setup);
    void Setup();
    void RebuildTracks();
    void TryAddTrack(::nfs::race::RaceParameters* race, const volatile int& mode,
                     const volatile int& group);
    void PublishFields();
    void StepTrack(int direction);
    void StepRegion(int direction);
    void StepTrackIncoming(const volatile int& direction);
    void StepRegionIncoming(const volatile int& direction);
    unsigned char HandleMouseWheel();
    void HandleMessage(volatile unsigned* arguments);

private:
    friend struct OnlineTrackViewScreen; // Reuse this ring owner's ClearTracks policy.
    struct Lifetime;
    struct Destruction;
    struct Allocation;
    static void ConstructBody(void*);
    static void ReleaseOne(void*);
    static void ReleaseRemaining(void*);
    static void DestroyBody(void*);
    static void ReleaseBase(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    void ClearTracks();
    void LinkTrack(::nfs::race::RaceParameters*, unsigned char locked,
                   const volatile int& group);
    void PublishControls();
    void PublishEmpty();
    void PublishRival(char* text);
    void PublishTrackName();
    void PublishStatistics(char* text);
    void PublishRaceTypeIcon();
    void AcceptTrack();
    void LeaveScreen(volatile unsigned* arguments);
    void OpenRace(volatile unsigned* arguments);
    void StoreRegion(unsigned char region);
    void SwitchTail(volatile unsigned* arguments, unsigned package);
};
static_assert(sizeof(TrackSelectionRow) == 0x14);
static_assert(sizeof(UITrackMapStreamer) == 0xd0);
static_assert(sizeof(TrackSelectionScreen) == 0x114);
static_assert(offsetof(TrackSelectionScreen, map) == 0x2c);
static_assert(offsetof(TrackSelectionScreen, tracks) == 0xfc);
static_assert(offsetof(TrackSelectionScreen, selected) == 0x104);
static_assert(offsetof(TrackSelectionScreen, selectedRace) == 0x108);
static_assert(offsetof(TrackSelectionScreen, mapWidget) == 0x10c);

} // namespace nfs::frontend
