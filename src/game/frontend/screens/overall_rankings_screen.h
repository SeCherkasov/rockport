#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {

// Only the storage witnessed by the overall-rankings screen's own methods.
struct __attribute__((may_alias)) OverallRankingsSlider {
    unsigned char unk00[0x58];
    volatile int dragDelta;
};
struct __attribute__((may_alias)) OverallRankingsScreen {
    BaseScreen base;
    volatile unsigned column;
    volatile unsigned page;
    volatile int sessionSlot;
    volatile int sessionResult;
    unsigned char record[0x224];
    void* volatile dialog;
    volatile unsigned char dirty;
    unsigned char unk265[3];
    volatile unsigned columnKeys[3];
    volatile unsigned word274;
    OverallRankingsSlider slider;
    volatile unsigned selectedRow;
    volatile unsigned char flag2D8;
    unsigned char unk2D9[0xb];
    void* volatile selectedEntry;
    volatile unsigned firstRow;
    void* volatile queryContext;
    volatile unsigned mode;
    const char* volatile selectedName;

    static OverallRankingsScreen* NFS_THISCALL Initialize(OverallRankingsScreen*, void* owner);
    static void NFS_THISCALL Destroy(OverallRankingsScreen*);
    static void NFS_THISCALL OpenSession(OverallRankingsScreen*);
    static void __attribute__((naked, noipa)) NFS_THISCALL Notify(OverallRankingsScreen*, unsigned, void*, unsigned, unsigned);
    static OverallRankingsScreen* __attribute__((naked, noipa)) NFS_THISCALL Delete(OverallRankingsScreen*, unsigned);
    static OverallRankingsScreen* __attribute__((naked, noipa)) Create(void*);

    // Native53D810/54B810: whole-screen void thiscall0 RET0 / signed-step RET4.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) PublishRows(OverallRankingsScreen*);
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) ScrollRows(OverallRankingsScreen*, int delta);

    // Native54B8D0: ignored DWORD, full int zero on every path, thiscall1 RET4.
    static int NFS_THISCALL __attribute__((force_align_arg_pointer)) RefreshSlotRows(OverallRankingsScreen*, int ignored);
    // Native53D740: inclusive signed range, thiscall2 RET8.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) ClearRows(OverallRankingsScreen*, int first, int last);
    // Native54BA90: borrowed result then whole screen, void cdecl2.
    static void __attribute__((force_align_arg_pointer)) CompleteSlotRequest(void* answer, OverallRankingsScreen* screen);

private:
    struct QueryPublication;
    struct RowPublication;
    struct Lifetime;
    struct Creation;
    struct TailDispatch;
    static void ConstructStorage(void*);
    static void InitializeStorage(Lifetime&);
    static void ConfigureLabels(OverallRankingsScreen*);
    static void ResetServices();
    static void DestroyStorage(void*);
    static void ReleaseLifetime(void*);
    static void ReopenSession(OverallRankingsScreen*);
    static void PublishBoardWidget(OverallRankingsScreen*);
    static void __attribute__((noipa)) RouteMessage(OverallRankingsScreen*, volatile unsigned*, TailDispatch*);
    static void __attribute__((naked, noipa)) ConstructSlider(Lifetime*);
    static void __attribute__((naked, noipa)) RegisterInitial(void* manager);
    static void __attribute__((naked, noipa)) RegisterCallback();
    static void __attribute__((naked, noipa)) PublishInitialLabels(OverallRankingsScreen*);
    static void __attribute__((naked, noipa)) PublishSummary(OverallRankingsScreen*);
    static int __attribute__((naked, noipa)) RequestRankings(OverallRankingsScreen*, void* callback, void* context);
    static unsigned __attribute__((naked, noipa)) SelectSessionSlot(OverallRankingsScreen*);
    static unsigned __attribute__((naked, noipa)) PublishBanner(const char* package, unsigned key, const char* title, unsigned first, unsigned button);
    static unsigned char __attribute__((naked, noipa)) FindPickedRow(OverallRankingsScreen*, volatile unsigned* arguments);
    static OverallRankingsScreen* __attribute__((noipa)) DeleteArguments(OverallRankingsScreen*, const volatile unsigned char*);
    static OverallRankingsScreen* CreateArguments(const volatile unsigned*);
    static void CreateStorage(void*);
    static void ReleaseCreation(void*);
};
static_assert(sizeof(OverallRankingsSlider) == 0x5c);
#define OVERALL_OFFSET(field, offset) static_assert(offsetof(OverallRankingsScreen, field) == offset)
OVERALL_OFFSET(column, 0x2c);
OVERALL_OFFSET(page, 0x30);
OVERALL_OFFSET(sessionSlot, 0x34);
OVERALL_OFFSET(sessionResult, 0x38);
OVERALL_OFFSET(record, 0x3c);
OVERALL_OFFSET(dialog, 0x260);
OVERALL_OFFSET(dirty, 0x264);
OVERALL_OFFSET(columnKeys, 0x268);
OVERALL_OFFSET(word274, 0x274);
OVERALL_OFFSET(slider, 0x278);
OVERALL_OFFSET(selectedRow, 0x2d4);
OVERALL_OFFSET(flag2D8, 0x2d8);
OVERALL_OFFSET(selectedEntry, 0x2e4);
OVERALL_OFFSET(firstRow, 0x2e8);
OVERALL_OFFSET(queryContext, 0x2ec);
OVERALL_OFFSET(mode, 0x2f0);
OVERALL_OFFSET(selectedName, 0x2f4);
#undef OVERALL_OFFSET
static_assert(sizeof(OverallRankingsScreen) == 0x2f8);

}  // namespace nfs::frontend
