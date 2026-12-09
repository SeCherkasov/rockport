#pragma once

#include "core/original.h"
#include "game/attrib/profiles/licensed_music_storage.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "game/frontend/widgets/option_text_datum.h"

namespace nfs::frontend {

// Borrowed settings and song prefixes. Snapshot bytes include the record padding.
struct __attribute__((may_alias)) EATraxPlaylistRecord {
    unsigned track;
    unsigned char playability;
    unsigned char unk_05[3];
};
struct __attribute__((may_alias)) EATraxSettings {
    unsigned char unk_00[0x7c];
    unsigned playbackOrder;
    unsigned char unk_80[0x2a4];
    EATraxPlaylistRecord playlist[1];
};
using EATraxSong = attrib::LicensedTrack;
struct __attribute__((may_alias)) EATraxRow {
    OptionTextDatum text;
    unsigned track;
    unsigned char playability;
    unsigned char unk_1d[3];
};

// Existing layout; factory571B60 proves the complete 0x10c allocation.
struct __attribute__((may_alias)) UIEATraxScreen {
    BaseScreen base;
    SliderRowList tracks;
    unsigned char unk_e0[4];
    void* header;
    unsigned char unk_e8[0x10];
    int visibleRows;
    int trackCount;
    EATraxPlaylistRecord* originalPlaylist;
    unsigned originalPlaybackOrder;
    unsigned char reordering;

    static UIEATraxScreen* __attribute__((naked, noipa)) Create(void* setup);
    static UIEATraxScreen* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Construct(UIEATraxScreen* self, void* setup);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        DestroyEntry(UIEATraxScreen* self);
    static UIEATraxScreen* NFS_THISCALL __attribute__((naked, noipa))
        Delete(UIEATraxScreen* self, unsigned flags);

    UIEATraxScreen* Initialize(void* setup);
    void Destroy();
    void BuildRows();
    void RefreshHeader();
    void ChangePlaybackOrder(unsigned message);
    void ScrollTracks(unsigned message);
    void ChangePlayability(unsigned message);
    void CommitRowOrder();
    unsigned OptionsUnchangedWord();
    unsigned RestoreOriginals();
    void AdvanceSelectionUnlessReordering();
    void MoveTrack(const volatile unsigned& messageCell);
    void PreviewSong();
    void HandleMessage(unsigned message);

    static EATraxSettings* CurrentSettings();
    static EATraxSong* Song(unsigned track);
    static unsigned PlayabilityCaption(unsigned char value);
    static void DeliverRefresh(int value = 0);

private:
    static UIEATraxScreen* __attribute__((noipa, force_align_arg_pointer))
        CreateBorrowed(void* const volatile& setup);
    static UIEATraxScreen* __attribute__((noipa, force_align_arg_pointer))
        DeleteFromFlags(UIEATraxScreen* self, const volatile unsigned char& flags);
    void BindHeader();
    void CaptureOriginals();
    void BuildMouseRows();
    void BuildSongRows();
    void AppendSongCaptions(EATraxRow* row, int index);
    void* FindWidget(const char* package, unsigned key);
    void PublishHeader(unsigned hash);
    void RenumberRows();
    void RequestLeave();
    void ApplyAndLeave();
    void ClosePackage();
};
static_assert(sizeof(UIEATraxScreen) == 0x10c);
static_assert(sizeof(EATraxPlaylistRecord) == 8);
static_assert(offsetof(EATraxSettings, playbackOrder) == 0x7c);
static_assert(offsetof(EATraxSettings, playlist) == 0x324);
static_assert(offsetof(EATraxSong, previewValue) == 0x10);
static_assert(sizeof(EATraxRow) == 0x20);
static_assert(offsetof(EATraxRow, track) == 0x18);
static_assert(offsetof(EATraxRow, playability) == 0x1c);
static_assert(offsetof(UIEATraxScreen, tracks) == 0x2c);
static_assert(offsetof(UIEATraxScreen, tracks) + offsetof(SliderRowList, selectedDatum) == 0x50);
static_assert(offsetof(UIEATraxScreen, tracks) + offsetof(SliderRowList, selectedRow) == 0x58);
static_assert(offsetof(UIEATraxScreen, tracks) + offsetof(SliderRowList, inputMessage) == 0xd4);
static_assert(offsetof(UIEATraxScreen, tracks) + offsetof(SliderRowList, unk_ac) == 0xd8);
static_assert(offsetof(UIEATraxScreen, header) == 0xe4);
static_assert(offsetof(UIEATraxScreen, visibleRows) == 0xf8);
static_assert(offsetof(UIEATraxScreen, trackCount) == 0xfc);
static_assert(offsetof(UIEATraxScreen, originalPlaylist) == 0x100);
static_assert(offsetof(UIEATraxScreen, originalPlaybackOrder) == 0x104);
static_assert(offsetof(UIEATraxScreen, reordering) == 0x108);
}  // namespace nfs::frontend
