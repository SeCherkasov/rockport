#include "game/audio/music/music_request_storage.h"
#include "game/attrib/profiles/licensed_music_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/music/sfxobj_pfeatrax.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void SummonChyron_595ed0(unsigned artist, unsigned title, unsigned album);
}  // namespace nfs::frontend



// ShowChyron, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004F4FC0, 90 bytes. Shows the chyron of the current track: the
// entry index comes from the 24-byte table at 0x008F2090 by +0x150;
// negative means none. The index is checked with `jg` against the size
// of the vector at 0x009123D0/0x009123D4 (a null vector counts as empty),
// so the index equal to the size still passes, as in the original. The
// entry's three words go to SummonChyron (0x00595ED0, cdecl) and bit 6
// of +0x114 is set. Thiscall, `ret`.
using Chyron4f4fc0ShowFn = void(unsigned a, unsigned b, unsigned c);

void NFS_THISCALL ShowChyron_4f4fc0(void* self) {
    auto* const obj = static_cast<SFXObj_PFEATrax*>(self);
    const int index = __builtin_bit_cast(int, static_cast<unsigned>(MusicRequestWord(
        At<unsigned>(self, 0x150), offsetof(MusicRequestSlot, selectedIndex))));
    if (index < 0) {
        return;
    }
    const auto& table = attrib::detail::licensedMusicStorage;
    auto* const begin = table.first;
    int size = 0;
    if (begin != nullptr) {
        size = static_cast<int>(
            (reinterpret_cast<unsigned char*>(table.last) -
             reinterpret_cast<unsigned char*>(begin)) >> 2);
    }
    if (index > size) {
        return;
    }
    const auto* const entry = begin[index];
    ::nfs::Named<Chyron4f4fc0ShowFn>(&::nfs::frontend::SummonChyron_595ed0)(
        reinterpret_cast<unsigned>(entry->artist), reinterpret_cast<unsigned>(entry->title),
        reinterpret_cast<unsigned>(entry->album));
    obj->field_114 |= 0x40u;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f4fc0, nfs::audio::ShowChyron_4f4fc0);
NFS_DIAGNOSTIC_CODE(0x004f4fc0, nfs::audio::ShowChyron_4f4fc0);
