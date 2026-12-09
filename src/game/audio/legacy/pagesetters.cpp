#include "game/audio/device/sound_settings_page.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// Setters on the sound block's parameter page: the 0x33 words are copied
// into a 0xCC-byte frame block (Snapshot_81e639), one field is changed and
// the block is pushed back (Adopt_81e6ae, audio/devicetables.cpp); both
// answers are dropped and the setter answers 0. The queries on the same
// page are in audio/devicepage.cpp. None of the three has a caller or a
// table entry in the image.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0081E639 Snapshot_81e639 and 0x0081E6AE Adopt_81e6ae: cdecl, one word
// each; the first writes 0xCC bytes, the second reads as many.

}  // namespace

// 0x0081B2E9, 44 bytes. The low byte of the value goes to +0x34 of the
// page. cdecl, one word, bare `ret`.
int SetPageByte34_81b2e9(int value) {
    unsigned char page[0xcc];
    ::nfs::audio::SoundSettingsPage::Snapshot(page);
    At<unsigned char>(page, 0x34) = static_cast<unsigned char>(value);
    ::nfs::audio::SoundSettingsPage::Adopt(page);
    return 0;
}

// 0x0081B782, 44 bytes. The value goes to the word at +0xC0 of the page.
// cdecl, one word, bare `ret`.
int SetPageWordC0_81b782(unsigned value) {
    unsigned char page[0xcc];
    ::nfs::audio::SoundSettingsPage::Snapshot(page);
    At<unsigned>(page, 0xc0) = value;
    ::nfs::audio::SoundSettingsPage::Adopt(page);
    return 0;
}

// 0x0081BA2B, 50 bytes. The two values go to the words at +0xC4 and +0xC8
// of the page, in that order. cdecl, two words, bare `ret`.
int SetPagePairC4_81ba2b(unsigned first, unsigned second) {
    unsigned char page[0xcc];
    ::nfs::audio::SoundSettingsPage::Snapshot(page);
    At<unsigned>(page, 0xc4) = first;
    At<unsigned>(page, 0xc8) = second;
    ::nfs::audio::SoundSettingsPage::Adopt(page);
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081b2e9, nfs::audio::SetPageByte34_81b2e9);
NFS_DIAGNOSTIC_CODE(0x0081b2e9, nfs::audio::SetPageByte34_81b2e9);
NFS_BIND_CODE(0x0081b782, nfs::audio::SetPageWordC0_81b782);
NFS_DIAGNOSTIC_CODE(0x0081b782, nfs::audio::SetPageWordC0_81b782);
NFS_BIND_CODE(0x0081ba2b, nfs::audio::SetPagePairC4_81ba2b);
NFS_DIAGNOSTIC_CODE(0x0081ba2b, nfs::audio::SetPagePairC4_81ba2b);
