#pragma once

#include "game/frontend/screens/icon_scroller_menu.h"
#include "game/frontend/career/rap_sheet_rival_streamer.h"

namespace nfs::frontend {
struct __attribute__((may_alias)) RapSheetMainScreen {
    IconScrollerMenu menu;
    unsigned char inRace;
    unsigned char challengeAvailable;
    unsigned char challengeLocked;
    unsigned char unk_14b;
    void* rivalWidget;
    void* descriptionWidget;
    unsigned textureHash;
    RapSheetRivalStreamer rival;

    RapSheetMainScreen* Initialize(void* setup);
    void Destroy();
    RapSheetMainScreen* Delete(const volatile unsigned& flags);
    static RapSheetMainScreen* Create(void* const& setup);
    void Prepare();
    void RefreshRival();
    void ScrollRival(int direction);
    void HandleMessage(unsigned message, void* payload, unsigned third,
                       volatile unsigned& fourth);
    void TextureReady();
    static void TextureReadyCallback(void* screen);

private:
    struct Lifetime;
    struct Allocation;
    struct Listener;
    struct ExitEvent;
    static void ConstructBody(void* payload);
    static void DestroyBody(void* payload);
    static void ReleaseLifetime(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    static void ConstructListener(void* payload);
    static void ReleaseListener(void* payload);
    static void ConstructExitEvent(void* payload);
    static void ReleaseExitEvent(void* payload);
    void AddListener(unsigned key, unsigned tag, unsigned page);
    void BindRivalWidgets();
    void RefreshChallenge(void* record);
    void PublishIdentity();
    void PublishCareerTotals();
    void OpenPendingPage();
    void OpenChallenge();
    void FinishExit(volatile unsigned& fourth);
    void* Widget(unsigned key);
    void* SettledWidget(unsigned key);
};
static_assert(sizeof(RapSheetMainScreen) == 0x190);
static_assert(offsetof(RapSheetMainScreen, inRace) == 0x148);
static_assert(offsetof(RapSheetMainScreen, challengeAvailable) == 0x149);
static_assert(offsetof(RapSheetMainScreen, challengeLocked) == 0x14a);
static_assert(offsetof(RapSheetMainScreen, rivalWidget) == 0x14c);
static_assert(offsetof(RapSheetMainScreen, descriptionWidget) == 0x150);
static_assert(offsetof(RapSheetMainScreen, textureHash) == 0x154);
static_assert(offsetof(RapSheetMainScreen, rival) == 0x158);
}  // namespace nfs::frontend
