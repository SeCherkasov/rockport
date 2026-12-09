#pragma once
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/race/parameters/race_parameters.h"
#include <cstddef>

namespace nfs::frontend {
struct __attribute__((may_alias)) ChallengeRaceRow {
    unsigned table;
    unsigned char unk_04[0x12];
    unsigned char locked;
    unsigned char won;
    race::RaceParameters* race;
};
// Create570CC0 allocates 0x1BC bytes. The inline streamer extent is bounded
// by its next observed field, not a claim about an independently sized type.
struct __attribute__((may_alias)) ChallengeSeriesScreen {
    BaseScreen base;
    ArrayScroller scroller;
    unsigned currentEvent;
    void* mapWidget;
    alignas(4) unsigned char mapStreamer[0xd0];
    unsigned trailingWord;

    ChallengeSeriesScreen* Initialize(volatile unsigned& setupWord);
    unsigned Destroy();
    ChallengeSeriesScreen* Delete(const volatile unsigned& flags);
    static ChallengeSeriesScreen* Create(void* const volatile& setup);
    void AddRace(volatile unsigned& raceWord);
    void FillRaces();
    void RefreshHeader();
    void AskRestartDialog();
    void HandleMessage(volatile unsigned* arguments);
private:
    enum class Credit { None, Base, Streamer };
    struct Lifetime;
    struct Allocation;
    static void ConstructBody(void*);
    static void DestroyBody(void*);
    static void ReleaseStage(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    void BuildIconRows(volatile unsigned& nodeWord);
    void BindMapWidget();
    void PublishRaceSummary(race::RaceParameters* race);
    void PublishGoal(race::RaceParameters* race);
    void PublishLockReason();
    void RefreshVisibleIcons();
    void StartSelectedRace(race::RaceParameters* race);
};
static_assert(sizeof(ChallengeRaceRow)==0x1c);
static_assert(offsetof(ChallengeRaceRow,locked)==0x16);
static_assert(offsetof(ChallengeRaceRow,race)==0x18);
static_assert(sizeof(ChallengeSeriesScreen)==0x1bc);
static_assert(offsetof(ChallengeSeriesScreen,scroller)==0x2c);
static_assert(offsetof(ChallengeSeriesScreen,currentEvent)==0xe0);
static_assert(offsetof(ChallengeSeriesScreen,mapWidget)==0xe4);
static_assert(offsetof(ChallengeSeriesScreen,mapStreamer)==0xe8);
static_assert(offsetof(ChallengeSeriesScreen,trailingWord)==0x1b8);
} // namespace nfs::frontend
