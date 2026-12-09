#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/device/sound_settings_page.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// More setters and one query on the sound block's parameter page, next to
// audio/pagesetters.cpp: the 0x33 words are copied into a 0xCC-byte frame
// block (0x0081E639), one field is changed or read, and a setter pushes
// the block back (0x0081E6AE, audio/devicetables.cpp); both answers are
// dropped. None of these has a caller or a table entry in the image.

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

// 0x0081E639 and 0x0081E6AE: cdecl, one word each; the first writes 0xCC
// bytes, the second reads as many.

}  // namespace

// 0x0081B186, 10 bytes. Stores the value in the word at 0x009C1AD0 (read
// by audio/modulestates.cpp); eax leaves holding it. No caller or
// reference in the image. Cdecl, one word, `ret`.
unsigned SetWord_81b186(unsigned value) {
    NFS_OBJ(bss_009C1AD0) = value;
    return value;
}

// 0x0081B2BD, 44 bytes. The low byte of the value goes to +0x3E of the
// page (ebp-0x1A over a page at ebp-0x58). Cdecl, one word, `ret`.
int SetPageByte3e_81b2bd(int value) {
    unsigned char page[0xcc];
    ::nfs::audio::SoundSettingsPage::Snapshot(page);
    At<unsigned char>(page, 0x3e) = static_cast<unsigned char>(value);
    ::nfs::audio::SoundSettingsPage::Adopt(page);
    return 0;
}

// 0x0081B315, 44 bytes. The value goes to the word at +0x20 of the page
// (ebp-0x38 over a page at ebp-0x58). Cdecl, one word, `ret`.
int SetPageWord20_81b315(unsigned value) {
    unsigned char page[0xcc];
    ::nfs::audio::SoundSettingsPage::Snapshot(page);
    At<unsigned>(page, 0x20) = value;
    ::nfs::audio::SoundSettingsPage::Adopt(page);
    return 0;
}

// 0x0081B73E, 44 bytes. The low byte of the value goes to +0x35 of the
// page (ebp-0x23 over a page at ebp-0x58). Cdecl, one word, `ret`.
int SetPageByte35_81b73e(int value) {
    unsigned char page[0xcc];
    ::nfs::audio::SoundSettingsPage::Snapshot(page);
    At<unsigned char>(page, 0x35) = static_cast<unsigned char>(value);
    ::nfs::audio::SoundSettingsPage::Adopt(page);
    return 0;
}

// 0x0081B9E8, 67 bytes. Query: puts 0.0f in *out first, then answers -5
// when `which` is not 0; otherwise snapshots the page (0x0081E639, no
// push back) and puts the byte at +0x43 (ebp-0x89 over a page at
// ebp-0xCC), loaded as an integer, times the float at 0x00890DC4 in *out
// (one `fstp DWORD`), answering 0. Cdecl, two words, `ret`.
int GetPageScaled43_81b9e8(int which, float* out) {
    *out = 0.0f;
    if (which != 0) {
        return -5;
    }
    unsigned char page[0xcc];
    ::nfs::audio::SoundSettingsPage::Snapshot(page);
    const int level = At<unsigned char>(page, 0x43);
    *out = static_cast<float>(level) * NFS_OBJ(earlySharedFloat0p01);
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081b186, nfs::audio::SetWord_81b186);
NFS_DIAGNOSTIC_CODE(0x0081b186, nfs::audio::SetWord_81b186);
NFS_BIND_CODE(0x0081b2bd, nfs::audio::SetPageByte3e_81b2bd);
NFS_DIAGNOSTIC_CODE(0x0081b2bd, nfs::audio::SetPageByte3e_81b2bd);
NFS_BIND_CODE(0x0081b315, nfs::audio::SetPageWord20_81b315);
NFS_DIAGNOSTIC_CODE(0x0081b315, nfs::audio::SetPageWord20_81b315);
NFS_BIND_CODE(0x0081b73e, nfs::audio::SetPageByte35_81b73e);
NFS_DIAGNOSTIC_CODE(0x0081b73e, nfs::audio::SetPageByte35_81b73e);
NFS_BIND_CODE(0x0081b9e8, nfs::audio::GetPageScaled43_81b9e8);
NFS_DIAGNOSTIC_CODE(0x0081b9e8, nfs::audio::GetPageScaled43_81b9e8);
