#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"

namespace nfs::frontend {
struct __attribute__((may_alias)) RaceEventRow {
    unsigned table;
    unsigned char unk_04[0x12];
    unsigned char unavailable;
    unsigned char unk_17;
    int eventIndex;
};
static_assert(sizeof(RaceEventRow) == 0x1c);
static_assert(offsetof(RaceEventRow, unavailable) == 0x16);
static_assert(offsetof(RaceEventRow, eventIndex) == 0x18);

// Native factory 0x571500 allocates 0x170 bytes; two independent table views.
struct __attribute__((may_alias)) RapSheetRaceEventsScreen {
    BaseScreen base;
    ArrayScroller events;
    unsigned char inRace;
    unsigned char unk_e1[3];
    UITrackMapStreamer* map;
    void* mapWidget;
    signed char eventOrder[0x80];
    unsigned char promptActive;
    unsigned char unk_16d[3];

    RapSheetRaceEventsScreen* Initialize(volatile unsigned& setupCell);
    void Destroy();
    RapSheetRaceEventsScreen* Delete(const volatile unsigned& flags);
    static RapSheetRaceEventsScreen* Create(void* const& setup);
    void BuildRows();
    void RefreshHeader();
    void PreviewSelection();
    unsigned Query(unsigned key, unsigned value);
    void HandleMessage(volatile unsigned& message, volatile unsigned& first,
                       volatile unsigned& second, volatile unsigned& third);

private:
    struct Lifetime;
    struct Allocation;
    struct EventConstruction;
    struct RowConstruction;
    static void ConstructBody(void*);
    static void DestroyBody(void*);
    static void Unwind(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    static void ConstructEvent(void*);
    static void ReleaseEvent(void*);
    static void ConstructRow(void*);
    static void ReleaseRow(void*);
    void BuildIconRows(volatile unsigned& scratch);
    void* FindIcon(const char* package, const volatile unsigned& key);
    void* FindWidget(unsigned key);
    void* FindWidgetIn(const char* package, unsigned key);
    unsigned SelectionPosition();
    RaceEventRow* RowAt(unsigned index);
    void HideEventIcons();
    void PublishVisibleIcons();
    void ConfirmSelection(unsigned inputMask);
    void StartSelection(volatile unsigned& allocationCell);
    void ShowTrackMap();
};
static_assert(sizeof(RapSheetRaceEventsScreen) == 0x170);
static_assert(offsetof(RapSheetRaceEventsScreen, events) == 0x2c);
static_assert(offsetof(RapSheetRaceEventsScreen, inRace) == 0xe0);
static_assert(offsetof(RapSheetRaceEventsScreen, map) == 0xe4);
static_assert(offsetof(RapSheetRaceEventsScreen, mapWidget) == 0xe8);
static_assert(offsetof(RapSheetRaceEventsScreen, eventOrder) == 0xec);
static_assert(offsetof(RapSheetRaceEventsScreen, promptActive) == 0x16c);
}  // namespace nfs::frontend
