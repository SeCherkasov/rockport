#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"

namespace nfs::frontend {
struct MilestoneRow;

enum class MilestoneRowKind : unsigned { Milestone, SpeedTrap };

struct __attribute__((may_alias)) MilestoneRowTable {
    void* unknown00;
    void* unknown04;
    using KindEntry = MilestoneRowKind NFS_THISCALL(const MilestoneRow*);
    KindEntry* volatile kind;
};
static_assert(offsetof(MilestoneRowTable, kind) == 0x08);
static_assert(sizeof(MilestoneRowTable) == 0x0c);

struct __attribute__((may_alias)) MilestoneRow {
    void InitializeMilestone(void* milestone);

    MilestoneRowKind Kind() const { return table->kind(this); }
    static MilestoneRowKind NFS_THISCALL MilestoneKind(const MilestoneRow*);
    static MilestoneRowKind NFS_THISCALL SpeedTrapKind(const MilestoneRow*);

    const MilestoneRowTable* volatile table;
    unsigned char unk_04[0x12];
    unsigned char unavailable;
    unsigned char completed;
    void* milestone;
    void* speedTrap;
};
static_assert(offsetof(MilestoneRow, unavailable) == 0x16);
static_assert(offsetof(MilestoneRow, milestone) == 0x18);

// Factory 0x571440 allocates 0xEC bytes; the scroller is a distinct table view.
struct __attribute__((may_alias)) RapSheetMilestonesScreen {
    BaseScreen base;
    ArrayScroller milestones;
    unsigned char inRace;
    unsigned char unk_e1[3];
    UITrackMapStreamer* map;
    void* mapWidget;

    RapSheetMilestonesScreen* Initialize(volatile unsigned& setupCell);
    void Destroy();
    RapSheetMilestonesScreen* Delete(const volatile unsigned& flags);
    static RapSheetMilestonesScreen* Create(void* const& setup);
    // Native 0x51F310: ECX screen, one milestone word, void RET4.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) AddMilestone(
        RapSheetMilestonesScreen* self, void* milestone);
    void BuildRows();
    void RefreshHeader();
    void PreviewSelection();
    int Query(unsigned key, unsigned value);
    void HandleMessage(volatile unsigned& message, volatile unsigned& first,
                       volatile unsigned& second, volatile unsigned& third);

private:
    struct Lifetime;
    struct Allocation;
    struct StartEvent;
    static void ConstructBody(void* payload);
    static void DestroyBody(void* payload);
    static void Unwind(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    static void ConstructStartEvent(void* payload);
    static void ReleaseStartEvent(void* payload);
    void BuildIconRows(volatile unsigned& scratch);
    void* FindIcon(const char* package, const volatile unsigned& key);
    void* FindWidget(unsigned key);
    unsigned SelectionPosition();
    MilestoneRow* RowAt(unsigned index);
    void PublishSelectionStatistics(MilestoneRow* row);
    void PublishVisibleIcons();
    void ConfirmSelection(unsigned inputMask);
    void StartSelection(volatile unsigned& allocationCell, volatile unsigned& flagCell);
    void ShowTrackMap();
};
static_assert(sizeof(RapSheetMilestonesScreen) == 0xec);
static_assert(offsetof(RapSheetMilestonesScreen, milestones) == 0x2c);
static_assert(offsetof(RapSheetMilestonesScreen, inRace) == 0xe0);
static_assert(offsetof(RapSheetMilestonesScreen, map) == 0xe4);
static_assert(offsetof(RapSheetMilestonesScreen, mapWidget) == 0xe8);
}  // namespace nfs::frontend
