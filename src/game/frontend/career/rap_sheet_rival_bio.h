#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/career/rap_sheet_rival_streamer.h"

namespace nfs::frontend {
// Factory 0x5713E0 allocates exactly 0x74 bytes.
struct __attribute__((may_alias)) RapSheetRivalBioScreen {
    BaseScreen menu;
    unsigned char inRace;
    unsigned char unk_2d[3];
    void* portraitWidget;
    void* descriptionWidget;
    void* extraWidget;
    RapSheetRivalStreamer rival;

    RapSheetRivalBioScreen* Initialize(volatile unsigned& setupCell);
    void Destroy();
    RapSheetRivalBioScreen* Delete(const volatile unsigned& flags);
    static RapSheetRivalBioScreen* Create(void* const& setup);
    void BindRivalWidgets();
    void HandleMessage(unsigned message);

private:
    struct Lifetime;
    struct Allocation;
    static void ConstructBody(void* payload);
    static void DestroyBody(void* payload);
    static void ReleaseLifetime(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    void Leave();
    void AdvanceCareerFlow();
    void ShowcaseRival();
    void PlayRivalMovie();
    void* FindWidget(unsigned key);
};
static_assert(sizeof(RapSheetRivalBioScreen) == 0x74);
static_assert(offsetof(RapSheetRivalBioScreen, inRace) == 0x2c);
static_assert(offsetof(RapSheetRivalBioScreen, portraitWidget) == 0x30);
static_assert(offsetof(RapSheetRivalBioScreen, descriptionWidget) == 0x34);
static_assert(offsetof(RapSheetRivalBioScreen, extraWidget) == 0x38);
static_assert(offsetof(RapSheetRivalBioScreen, rival) == 0x3c);
}  // namespace nfs::frontend
