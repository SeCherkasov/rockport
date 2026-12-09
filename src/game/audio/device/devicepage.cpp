#include "game/audio/device/sound_settings_page.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// Queries answered from a copy of the sound block's parameter page, the
// 0x33 words Snapshot_81e639 (audio/devicetables.cpp) copies out of
// 0x009C2020.

namespace nfs::audio {

// 0x0081E639, Snapshot_81e639: cdecl, one word; it writes 0xCC bytes.

// 0x0081B5DB, 54 bytes. No caller in the image. `*out` is cleared and the
// page is copied into a 0xCC-byte frame block (0x0081E639, answer
// dropped); a nonzero `which` then answers -5 with `*out` left at 0,
// otherwise the page's byte at +0x6 goes to `*out` and the answer is 0.
// Cdecl, bare `ret`.
int QueryPageByte6_81b5db(int which, int* out) {
    *out = 0;
    unsigned char page[0xcc];
    ::nfs::audio::SoundSettingsPage::Snapshot(page);
    if (which != 0) {
        return -5;
    }
    *out = page[0x6];
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081b5db, nfs::audio::QueryPageByte6_81b5db);
NFS_DIAGNOSTIC_CODE(0x0081b5db, nfs::audio::QueryPageByte6_81b5db);
