#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/legacy/subtitler.h"

namespace nfs::frontend {

struct __attribute__((may_alias)) InGameAnyTutorialScreen {
    BaseScreen base;
    SubTitler subtitles;
    unsigned char savedControllerPrompts;
    unsigned char unk_4d[3];

    InGameAnyTutorialScreen* Initialize(volatile unsigned& setupCell);
    void Destroy();
    InGameAnyTutorialScreen* Delete(const volatile unsigned& flagsCell);
    static InGameAnyTutorialScreen* Create(const volatile unsigned& setupCell);
    void WaitForLoading();
    void PrepareTutorial();
    void HandleMessage(unsigned message);
};
static_assert(sizeof(SubTitler) == 0x20);
static_assert(sizeof(InGameAnyTutorialScreen) == 0x50);
static_assert(offsetof(InGameAnyTutorialScreen, subtitles) == 0x2c);
static_assert(offsetof(InGameAnyTutorialScreen, savedControllerPrompts) == 0x4c);

}  // namespace nfs::frontend
