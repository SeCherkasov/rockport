#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"

namespace nfs::race { struct RaceParameters; }

namespace nfs::frontend {

struct __attribute__((may_alias)) SafehouseRaceRow {
    unsigned table;
    unsigned char unk_4[0x12];
    unsigned char unavailable;
    unsigned char completed;
    race::RaceParameters* race;
};
static_assert(sizeof(SafehouseRaceRow) == 0x1c);
static_assert(offsetof(SafehouseRaceRow, unavailable) == 0x16);
static_assert(offsetof(SafehouseRaceRow, race) == 0x18);

// Allocation 570F00 proves 1BC bytes. The map streamer and scroller retain
// their existing cleanup contracts; the two tables describe distinct views.
struct __attribute__((may_alias)) SafehouseRaceSheet {
    BaseScreen base;
    ArrayScroller races;
    UITrackMapStreamer map;
    void* mapWidget;
    unsigned char inRace;
    unsigned char currentBinOnly;
    unsigned char unk_1b6[2];
    int mappedIndex;

    SafehouseRaceSheet* Initialize(void* volatile& setupCell);
    void Destroy();
    SafehouseRaceSheet* Delete(const volatile unsigned& flags);
    static SafehouseRaceSheet* Create(void* const& setup);
    unsigned char AddRace(race::RaceParameters* volatile& participantCell);
    void Refill();
    void RefreshHeader();
    void HandleMessage(unsigned message, unsigned object, unsigned first,
                       volatile unsigned& secondCell);

private:
    struct Lifetime;
    struct Allocation;
    struct IconConstruction;
    struct RowConstruction;
    struct StartEvent;
    static void ConstructBody(void* payload);
    static void DestroyBody(void* payload);
    static void ReleaseStage(void* payload);
    static void Unwind(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    static void ConstructIcon(void* payload);
    static void ReleaseIcon(void* payload);
    static void ConstructRow(void* payload);
    static void ReleaseRow(void* payload);
    static void ConstructStartEvent(void* payload);
    static void ReleaseStartEvent(void* payload);
    void BuildIconRows(void* volatile& scratch);
    void PublishRaceStatistics(race::RaceParameters* race);
    void PublishVisibleRows();
    void RefreshTrackMap();
    void ConfirmSelection(unsigned inputMask);
    void StartSelectedRace(volatile unsigned& scratch);
};

static_assert(sizeof(SafehouseRaceSheet) == 0x1bc);
static_assert(offsetof(SafehouseRaceSheet, races) == 0x2c);
static_assert(offsetof(SafehouseRaceSheet, map) == 0xe0);
static_assert(offsetof(SafehouseRaceSheet, mapWidget) == 0x1b0);
static_assert(offsetof(SafehouseRaceSheet, inRace) == 0x1b4);
static_assert(offsetof(SafehouseRaceSheet, currentBinOnly) == 0x1b5);
static_assert(offsetof(SafehouseRaceSheet, mappedIndex) == 0x1b8);

}  // namespace nfs::frontend
