#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/device/sound_settings_page.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// Two more queries on the sound block's parameter page, next to
// audio/pagesetters.cpp and audio/pagesetters2.cpp: the 0x33 words are
// copied into a 0xCC-byte frame block (0x0081E639,
// audio/devicetables.cpp), one field is read. Neither has a caller or a
// table entry in the image.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0081E639, Snapshot_81e639: cdecl, one word; writes 0xCC bytes; its
// answer is dropped by both bodies here.

// 0x0081B297, 38 bytes. The page is snapshotted, then the 16-bit word at
// +0x24 (ebp-0xA8 over a page at ebp-0xCC), zero-extended, goes to *out;
// answers 0. Cdecl, one word, bare `ret`.
int GetPageWord24_81b297(unsigned* out) {
    unsigned char page[0xcc];
    ::nfs::audio::SoundSettingsPage::Snapshot(page);
    *out = At<unsigned short>(page, 0x24);
    return 0;
}

// 0x0081B701, 61 bytes. The page is snapshotted first; a nonzero `which`
// then answers -5 with *out untouched, otherwise the byte at +0x38
// (ebp-0x94 over a page at ebp-0xCC), loaded as an integer, times the
// float at 0x00890DC4 goes to *out (one `fstp DWORD`) and the answer is
// 0. Cdecl, two words, bare `ret`.
int GetPageScaled38_81b701(int which, float* out) {
    unsigned char page[0xcc];
    ::nfs::audio::SoundSettingsPage::Snapshot(page);
    if (which != 0) {
        return -5;
    }
    const int level = At<unsigned char>(page, 0x38);
    *out = static_cast<float>(level) * NFS_OBJ(earlySharedFloat0p01);
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081b297, nfs::audio::GetPageWord24_81b297);
NFS_DIAGNOSTIC_CODE(0x0081b297, nfs::audio::GetPageWord24_81b297);
NFS_BIND_CODE(0x0081b701, nfs::audio::GetPageScaled38_81b701);
NFS_DIAGNOSTIC_CODE(0x0081b701, nfs::audio::GetPageScaled38_81b701);
