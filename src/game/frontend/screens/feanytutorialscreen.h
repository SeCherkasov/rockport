#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/legacy/subtitler.h"

namespace nfs::frontend {

struct __attribute__((may_alias)) FEAnyTutorialScreen {
    BaseScreen base;
    unsigned char unk_2c[0xc];
    unsigned unk_38;
    SubTitler subtitles;

    FEAnyTutorialScreen* Initialize(volatile unsigned& setupCell);
    void Destroy();
    FEAnyTutorialScreen* Delete(const volatile unsigned& flagsCell);
    static FEAnyTutorialScreen* Create(const volatile unsigned& setupCell);
    void PrepareTutorial(volatile unsigned char& untouched);
    void HandleMessage(unsigned message);
};

static_assert(sizeof(SubTitler) == 0x20);
static_assert(sizeof(FEAnyTutorialScreen) == 0x5c);
static_assert(offsetof(FEAnyTutorialScreen, base) == 0);
static_assert(offsetof(FEAnyTutorialScreen, unk_38) == 0x38);
static_assert(offsetof(FEAnyTutorialScreen, subtitles) == 0x3c);

}  // namespace nfs::frontend
