#pragma once
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/slider_row_list.h"
#include <cstddef>
namespace nfs::frontend {
typedef unsigned FeedbackWord __attribute__((may_alias));
struct __attribute__((may_alias)) FeedbackMessage { FeedbackWord words[4]; };
// Table 89E2DC; Create558290 allocates the entire 0xf4-byte screen.
struct __attribute__((may_alias)) OnlineFeedbackScreen {
    BaseScreen base;
    void* dialog;
    unsigned char locked;
    unsigned char unk_31[3];
    SliderRowList choices;
    unsigned char returnArmed;
    unsigned char unk_e9[3];
    void* mouseRegion;
    unsigned errorCode;

    OnlineFeedbackScreen* Initialize(volatile FeedbackWord& setup);
    void Destroy();
    OnlineFeedbackScreen* Delete(volatile FeedbackWord& flags);
    static OnlineFeedbackScreen* Create(volatile FeedbackWord& setup);
    unsigned Notify(volatile FeedbackMessage& message);
    void Step(int delta);
    void SubmitReport();
    void SettleSelection();
private:
    struct Lifetime;
    struct Allocation;
    static void ConstructBody(void*);
    static void DestroyBody(void*);
    static void ReleaseStages(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    void PublishSelectedTitle(unsigned row);
    void RefreshSelectedRow(unsigned row);
    void OpenResultDialog();
    unsigned ReturnToFriendDialog(volatile FeedbackMessage& message);
};
static_assert(sizeof(OnlineFeedbackScreen) == 0xf4);
static_assert(offsetof(OnlineFeedbackScreen, dialog) == 0x2c);
static_assert(offsetof(OnlineFeedbackScreen, locked) == 0x30);
static_assert(offsetof(OnlineFeedbackScreen, choices) == 0x34);
static_assert(offsetof(OnlineFeedbackScreen, returnArmed) == 0xe8);
static_assert(offsetof(OnlineFeedbackScreen, mouseRegion) == 0xec);
static_assert(offsetof(OnlineFeedbackScreen, errorCode) == 0xf0);
} // namespace nfs::frontend
