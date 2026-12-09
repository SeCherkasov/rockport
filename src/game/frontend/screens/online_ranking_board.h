#pragma once

#include "core/original.h"
#include "game/frontend/legacy/class_0089f044.h"

namespace nfs::frontend {
// Controller of the existing online ranking board view, not another physical
// object layout. The legacy view's constructor/table/offset proof is retained.
class OnlineRankingBoard {
public:
    // Native 0x5584D0: whole board ECX, no stack words, void RET0.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) PublishRows(
        Class_0089F044* self);
    // Native 0x5603A0: whole board ECX, one signed step DWORD, void RET4.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) AdvanceCursor(
        Class_0089F044* self, int step);

    // Native 0x558910: unread DWORD argument, full EAX zero, RET4.
    static int NFS_THISCALL __attribute__((force_align_arg_pointer)) RefreshSelection(
        Class_0089F044* self, unsigned unused);
    // Native 0x5602F0: signed visible-list movement, void RET4.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) MoveVisibleCursor(
        Class_0089F044* self, int delta);

    // Native 0x5625C0: raw message plus three DWORDs, void RET 0x10.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) HandleMessage(
        Class_0089F044* self, unsigned message, unsigned first,
        unsigned second, unsigned third);

    // Native 0x560220: whole-board pending action, void RET0.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) StartPendingAction(
        Class_0089F044* self);

    // Native 0x558A70: answer then whole board, cdecl2 / RET0.
    static void __attribute__((force_align_arg_pointer)) CompletePendingAction(
        void* answer, Class_0089F044* self);

    // Native 0x54DFA0: borrowed counters, signed row, raw key; void RET0xC.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) PublishStatisticColumns(
        Class_0089F044* self, void* counters, int row, unsigned key);

    // Native statistic publications 0x541E00/80/A0, 0x541F00/F0: full board
    // ECX, raw key plus counters/value DWORDs, void RET8.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) PublishPercentage(
        Class_0089F044* self, unsigned key, void* counters);
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) PublishCount(
        Class_0089F044* self, unsigned key, unsigned value);
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) PublishAverage(
        Class_0089F044* self, unsigned key, void* counters);
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) PublishShare(
        Class_0089F044* self, unsigned key, void* counters);
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) PublishSpeed(
        Class_0089F044* self, unsigned key, int value);

    // Native 0x542070: whole-board sort request, void thiscall0 RET0.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) RequestColumnSort(
        Class_0089F044* self);

    // Native 0x541F70: retire the named position entry, void thiscall1 RET4.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) RetirePosition(
        Class_0089F044* self, int index);

    // Native 0x541C30: publish the whole position panel, void thiscall0 RET0.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) RefreshPositionPanel(
        Class_0089F044* self);

    // Native 0x558AF0: incoming ECX is the embedded session at board+2C.
    // Keep the native void thiscall0 RET0 boundary and recover the whole board.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) Abandon(
        void* self);

    // Native 0x514600: cdecl4; unread owner word, signed sort word, two
    // borrowed rows; full signed int result and caller stack cleanup.
    static int __attribute__((force_align_arg_pointer)) CompareRows(
        void* owner, int column, const void* left, const void* right);

private:
    struct RowComparison;
    struct PositionPanelPublication;
    static void RetireSortArrow(Class_0089F044* self, unsigned direction);
    static void SubmitSortRequest(Class_0089F044* self, unsigned sort);
    struct StatisticColumns;
    static void PublishPendingActionCompletion(void* answer, Class_0089F044* self);
    static void PublishPendingActionResult(Class_0089F044* self, int started);
    struct Publication;
    struct SelectionRefresh;
    struct MessageDispatch;
};
}  // namespace nfs::frontend
