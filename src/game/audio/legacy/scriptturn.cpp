#include "core/hook.h"
#include "core/original.h"
#include "game/net/legacy/cwebofferug2.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void RewriteActionLine_842cf0(void* buffer, int index);
}  // namespace nfs::audio
namespace nfs::sweep49 {
int Step_844150(void* self);
}  // namespace nfs::sweep49



// An owner of a script parser (the parser object at +0x04, see
// 0x00844150 and 0x00842CF0) driving it one turn at a time.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// Slots +0x24 and +0x38 of the owner: thiscall, called with nothing pushed
// (+0x38 through a tail jump over the caller's own frame).
using Index78d5a0Fn = int NFS_THISCALL(void* self);
using Done78d5a0Fn = void NFS_THISCALL(void* self);
// 0x00844150, cdecl, one word: one parser turn, 0 while waiting.
using Turn78d5a0Fn = int(void* parser);
// 0x00842CF0, cdecl, two words: rewrite action line `index`.
using Rewrite78d5a0Fn = void(void* parser, int index);

// 0x0078D5A0, 92 bytes. Takes an index from slot +0x24, runs one turn of the
// parser at +0x04 (0x00844150) and, with an index below 10 (signed `setl`),
// rewrites that action line (0x00842CF0). When the turn answered nonzero or
// the index was below 10, +0xF0 is cleared and slot +0x38 finishes (tail
// jump). Nothing in the image names this address. Thiscall, bare `ret`.
void NFS_THISCALL Turn_78d5a0(void* self) {
    auto* const obj = static_cast<::nfs::net::CWebOfferUG2*>(self);
    const int index = Slot<Index78d5a0Fn>(self, 0x24)(self);
    const bool moved =
        ::nfs::Named<Turn78d5a0Fn>(&::nfs::sweep49::Step_844150)(At<void*>(self, 0x4)) != 0;
    const bool low = index < 10;
    if (low) {
        ::nfs::Named<Rewrite78d5a0Fn>(&::nfs::audio::RewriteActionLine_842cf0)(At<void*>(self, 0x4),
                                                   index);
    }
    if (moved || low) {
        obj->field_f0 = 0;
        Slot<Done78d5a0Fn>(self, 0x38)(self);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0078D5A0, nfs::audio::Turn_78d5a0);
NFS_DIAGNOSTIC_CODE(0x0078D5A0, nfs::audio::Turn_78d5a0);
