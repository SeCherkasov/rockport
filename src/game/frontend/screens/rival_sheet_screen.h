#pragma once

#include "game/frontend/career/rap_sheet_rival_streamer.h"

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/menuscreen.h"

namespace nfs::frontend {

// The factory allocates 0x6C bytes; only the screen prefix and reader extent
// are witnessed here. The reader owns its observed 0x38-byte prefix.
struct __attribute__((may_alias)) RivalSheetScreen {
    MenuScreen base;
    void* volatile record;
    void* volatile rivalWidget;
    RapSheetRivalStreamer reader;

    static RivalSheetScreen* __attribute__((naked, noipa)) NFS_THISCALL Initialize(void*, void*);
    static void NFS_THISCALL Destroy(RivalSheetScreen*);
    static void NFS_THISCALL Notify(RivalSheetScreen*, unsigned, unsigned, unsigned, unsigned);
    static RivalSheetScreen* __attribute__((naked, noipa)) Create(void*);
    static RivalSheetScreen* __attribute__((naked, noipa)) NFS_THISCALL Delete(RivalSheetScreen*, unsigned);

private:
    struct Lifetime;
    struct Creation;
    static RivalSheetScreen* InitializeArguments(RivalSheetScreen*, const volatile unsigned*);
    static void ConstructStorage(void*);
    static void DestroyStorage(void*);
    static void ReleaseOne(void*);
    static void ReleaseLifetime(void*);
    static void ConfigureContent(RivalSheetScreen*, void*);
    static void ConfigureRival(RivalSheetScreen*, unsigned);
    static void ConfigureLogos(RivalSheetScreen*, void*);
    static void ConfigureTags(RivalSheetScreen*);
    static void __attribute__((naked, noipa)) PublishWide(RivalSheetScreen*);
    static void __attribute__((naked, noipa)) PublishCaption(RivalSheetScreen*, char*, unsigned);
    static void* __attribute__((naked, noipa)) PublishCountAndName(RivalSheetScreen*);
    static void __attribute__((naked, noipa)) SetWidgetWord(const char*, unsigned, unsigned);
    static void __attribute__((naked, noipa)) SetWidgetTag(const char*, unsigned, unsigned);
    static RivalSheetScreen* CreateArguments(const volatile unsigned*);
    static void CreateStorage(void*);
    static void ReleaseCreation(void*);
    static RivalSheetScreen* DeleteArguments(RivalSheetScreen*, const volatile unsigned char*);
};
static_assert(offsetof(RivalSheetScreen, record) == 0x2c);
static_assert(offsetof(RivalSheetScreen, rivalWidget) == 0x30);
static_assert(offsetof(RivalSheetScreen, reader) == 0x34);
static_assert(sizeof(RivalSheetScreen) == 0x6c);

}  // namespace nfs::frontend
