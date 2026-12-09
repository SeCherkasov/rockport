#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/career/rap_sheet_rival_streamer.h"

namespace nfs::frontend {

// Rival reputation screen: constructor 0x00561260, factory 0x00571380
// allocates 0x80; the established 0x38-byte streamer starts at +0x48.
// The borrowed race record/widgets retain their existing field profiles.
struct __attribute__((may_alias)) uiRepSheetRival {
    BaseScreen base;
    unsigned char field_2c;
    unsigned char field_2d;
    unsigned char field_2e;
    unsigned char pad_2f[0x1];
    void* field_30;
    void* field_34;
    void* field_38;
    void* field_3c;
    void* field_40;
    void* field_44;
    RapSheetRivalStreamer streamer;

    static uiRepSheetRival* Create(void* data);
    static uiRepSheetRival* NFS_THISCALL Construct(uiRepSheetRival* self, void* data);
    static void NFS_THISCALL Notify(uiRepSheetRival* self, unsigned key,
                                    unsigned unused1, unsigned unused2, unsigned unused3);

private:
    struct Creation;
    void InitializeContent(void* data);
    static void QueueFade();
    void PublishMode(void* data);
    void ConfirmSelection();
    void RequestOverview();
    static void PostOutro();
    static void AdvanceCareer();
    void SubmitRacingSelection();
    static void CommitRace(void* owner);
};

static_assert(sizeof(uiRepSheetRival) == 0x80);
static_assert(offsetof(uiRepSheetRival, base) == 0);
static_assert(offsetof(uiRepSheetRival, streamer) == 0x48);

static_assert(offsetof(uiRepSheetRival, field_2c) == 0x2c);
static_assert(offsetof(uiRepSheetRival, field_2d) == 0x2d);
static_assert(offsetof(uiRepSheetRival, field_2e) == 0x2e);
static_assert(offsetof(uiRepSheetRival, field_30) == 0x30);
static_assert(offsetof(uiRepSheetRival, field_34) == 0x34);
static_assert(offsetof(uiRepSheetRival, field_38) == 0x38);
static_assert(offsetof(uiRepSheetRival, field_3c) == 0x3c);
static_assert(offsetof(uiRepSheetRival, field_40) == 0x40);
static_assert(offsetof(uiRepSheetRival, field_44) == 0x44);

}  // namespace nfs::frontend
