#pragma once
#include <cstddef>
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {
// Table 0x0089E908; the allocation at 0x0055EAE0 proves the 0x288-byte extent.
// The accepted PersonalRankingsRequest owns requests and destruction of storage.
struct __attribute__((may_alias)) OnlinePersonalRankingsScreen final {
    BaseScreen base;
    void* waitDialog;
    unsigned char requestCompleted;
    unsigned char unk_31[3];
    unsigned categoryKeys[3];
    unsigned category;
    unsigned status;
    unsigned char rankingsStorage[0x228];
    unsigned unk_270;
    unsigned slotBase;
    unsigned requestSlot;
    unsigned requestStatus;
    unsigned rankingKind;
    unsigned char unk_284[4];

    OnlinePersonalRankingsScreen* Initialize(void* setup);
    void Destroy();
    OnlinePersonalRankingsScreen* Delete(const volatile unsigned& flags);
    static OnlinePersonalRankingsScreen* Create(void* const volatile& setup);
    void HandleMessage(volatile unsigned* arguments);

    // Native 0x523BE0: borrowed reply then this whole screen; void cdecl2 RET0.
    static void __attribute__((force_align_arg_pointer)) ReceiveStatistics(
        void* record, OnlinePersonalRankingsScreen* screen);

private:
    struct Construction;
    struct Allocation;
    void PublishTitle();
    void ChangeCategory(bool forward);
    void RetryOrExplain();
    void Leave(volatile unsigned* arguments);
    void RequestRanks();
    static void ConstructBody(void*);
    static void ReleaseBase(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
};
static_assert(sizeof(OnlinePersonalRankingsScreen) == 0x288);
static_assert(offsetof(OnlinePersonalRankingsScreen, waitDialog) == 0x2c);
static_assert(offsetof(OnlinePersonalRankingsScreen, requestCompleted) == 0x30);
static_assert(offsetof(OnlinePersonalRankingsScreen, categoryKeys) == 0x34);
static_assert(offsetof(OnlinePersonalRankingsScreen, category) == 0x40);
static_assert(offsetof(OnlinePersonalRankingsScreen, status) == 0x44);
static_assert(offsetof(OnlinePersonalRankingsScreen, rankingsStorage) == 0x48);
static_assert(offsetof(OnlinePersonalRankingsScreen, unk_270) == 0x270);
static_assert(offsetof(OnlinePersonalRankingsScreen, slotBase) == 0x274);
static_assert(offsetof(OnlinePersonalRankingsScreen, requestSlot) == 0x278);
static_assert(offsetof(OnlinePersonalRankingsScreen, requestStatus) == 0x27c);
static_assert(offsetof(OnlinePersonalRankingsScreen, rankingKind) == 0x280);
} // namespace nfs::frontend
