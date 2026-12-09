#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/career/rap_sheet_rival_streamer.h"

namespace nfs::frontend {
struct __attribute__((may_alias)) RivalRewardPick {
    volatile unsigned identifier;
    volatile unsigned amount;
    union {
        volatile unsigned selectionBits;
        struct {
            volatile unsigned char selected;
            unsigned char opaque[3];
        };
    };
};
static_assert(sizeof(RivalRewardPick) == 0x0c);

// Allocation 0xBC at 571576; table 008B7DF8 is distinct from GarageScreen.
struct __attribute__((may_alias)) CareerRivalSelectionScreen {
    BaseScreen base;
    volatile int pickCount;
    void* volatile portrait;
    void* volatile description;
    void* volatile extra;
    RapSheetRivalStreamer streamer;
    RivalRewardPick picks[6];

    CareerRivalSelectionScreen* Initialize(volatile unsigned& setupCell);
    void Destroy();
    CareerRivalSelectionScreen* Delete(const volatile unsigned char* flags);
    static CareerRivalSelectionScreen* Create(const volatile unsigned& setupCell);
    void HandleMessage(const volatile unsigned* arguments);
    int CountSelected() const;

private:
    struct Lifetime;
    struct Allocation;
    static void ConstructBody(void*);
    static void ReleaseOne(void*);
    static void ReleaseStages(void*);
    static void DestroyBody(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    void CollectRewardPicks(volatile unsigned& counter);
    void ShuffleRewardPicks(volatile unsigned& counter);
    void BindRivalWidgets();
    void PublishCaptions(unsigned hash);
    void PostRequest(unsigned message);
    void PublishUnlockedRewards();
    void ApplySelectedReward(const volatile unsigned* arguments);
    void UpdatePickWidget(const volatile unsigned* arguments, bool focusChanged);
    RivalRewardPick* Pick(int index);
    const char* Package() const;
};
static_assert(offsetof(CareerRivalSelectionScreen, pickCount) == 0x2c);
static_assert(offsetof(CareerRivalSelectionScreen, portrait) == 0x30);
static_assert(offsetof(CareerRivalSelectionScreen, streamer) == 0x3c);
static_assert(offsetof(CareerRivalSelectionScreen, picks) == 0x74);
static_assert(sizeof(CareerRivalSelectionScreen) == 0xbc);
}  // namespace nfs::frontend
