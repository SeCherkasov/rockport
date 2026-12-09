#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/legacy/subtitler.h"

namespace nfs::frontend {

// FEAnyMovieScreen storage, allocated by the 0x54ef10 factory.
struct __attribute__((may_alias)) FEAnyMovieScreen {
    BaseScreen base;
    SubTitler subtitles;
    unsigned char garageNotified;
    unsigned char savedControllerPrompts;
    unsigned char unk_4e[2];

    static FEAnyMovieScreen* __attribute__((naked, noipa)) NFS_THISCALL Initialize(
        void* storage, void* setup);
    static void NFS_THISCALL Destroy(FEAnyMovieScreen* screen);
    static void __attribute__((naked, noipa)) LaunchMovie(const char* package, const char* movie);
    static void __attribute__((naked, noipa)) PrepareSafehouseIntro();
    static FEAnyMovieScreen* __attribute__((naked, noipa)) Create(void* setup);
    static FEAnyMovieScreen* __attribute__((naked, noipa)) NFS_THISCALL Delete(
        FEAnyMovieScreen* screen, unsigned flags);

private:
    struct Lifetime;
    struct Creation;
    static FEAnyMovieScreen* InitializeArguments(FEAnyMovieScreen*, volatile unsigned*);
    static void ConstructStorage(void*);
    static void DestroyStorage(void*);
    static void ReleaseOne(void*);
    static void ReleaseRemaining(void*);
    static FEAnyMovieScreen* CreateArguments(const volatile unsigned*);
    static void CreateStorage(void*);
    static void ReleaseCreation(void*);
    static FEAnyMovieScreen* DeleteArguments(FEAnyMovieScreen*, const volatile unsigned char*);
    static unsigned ShowMoviePackage();
};

static_assert(sizeof(SubTitler) == 0x20);
static_assert(offsetof(FEAnyMovieScreen, subtitles) == 0x2c);
static_assert(offsetof(FEAnyMovieScreen, subtitles.field_4) == 0x30);
static_assert(offsetof(FEAnyMovieScreen, subtitles.field_1c) == 0x48);
static_assert(offsetof(FEAnyMovieScreen, garageNotified) == 0x4c);
static_assert(offsetof(FEAnyMovieScreen, savedControllerPrompts) == 0x4d);
static_assert(sizeof(FEAnyMovieScreen) == 0x50);

}  // namespace nfs::frontend
