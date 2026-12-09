#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// Observed prefix of the personal rankings screen. Construction, allocation
// size and the contents of its embedded rankings array remain separate owners.
struct PersonalRankingsRequest final {
    unsigned table;
    unsigned char reserved04[0x0c];
    void* package;
    unsigned char reserved14[0x18];
    void* waitDialog;
    unsigned char requestCompleted;
    unsigned char reserved31[0x0f];
    int category;
    unsigned char reserved44[4];
    unsigned char rankingsStorage[0x22c];
    int slotBase;
    int requestSlot;
    int requestStatus;
    int rankingKind;

    static void NFS_THISCALL RequestRanks(void* screen);
    static void NFS_THISCALL Destroy(void* screen);

    // Native 0x53D6D0: borrowed result then screen, void cdecl2 RET0.
    static void __attribute__((force_align_arg_pointer)) Complete(
        void* record, PersonalRankingsRequest* screen);

    // Native 0x53D1D0: whole borrowed screen, int status, thiscall0 RET0.
    static int NFS_THISCALL __attribute__((force_align_arg_pointer)) RefreshStatistics(
        PersonalRankingsRequest* screen);

private:
    struct StatisticsPublication;
    struct Destruction;
    void PresentResult(int status);
    void DismissWaitDialog();
    void ReleaseOverlayFlag();
    static void DestroyStorage(void* state);
    static void ReleaseBase(void* state);
};

static_assert(offsetof(PersonalRankingsRequest, package) == 0x10);
static_assert(offsetof(PersonalRankingsRequest, waitDialog) == 0x2c);
static_assert(offsetof(PersonalRankingsRequest, requestCompleted) == 0x30);
static_assert(offsetof(PersonalRankingsRequest, category) == 0x40);
static_assert(offsetof(PersonalRankingsRequest, rankingsStorage) == 0x48);
static_assert(offsetof(PersonalRankingsRequest, slotBase) == 0x274);
static_assert(offsetof(PersonalRankingsRequest, requestSlot) == 0x278);
static_assert(offsetof(PersonalRankingsRequest, requestStatus) == 0x27c);
static_assert(offsetof(PersonalRankingsRequest, rankingKind) == 0x280);

} // namespace nfs::frontend
