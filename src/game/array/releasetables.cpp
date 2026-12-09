#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/state/engine_sound_registries.h"

// 0x004F30D0 -- 289 bytes, cdecl (plain `ret`), no arguments. It empties four
// arrays and gives their blocks back. The four are laid out alike, and the
// address named here is the array itself, whose first word is its table of
// functions:
//
//   0x00914660  pairs of words   (the one 0x004EBD10 adds to)
//   0x009147A4
//   0x00914614
//   0x00914958
//
//   +0x00  the table of functions      +0x08  how many will fit
//   +0x04  the elements                +0x0C  how many there are
//
// Each of the four is done twice over, and the two halves are separate in the
// original as they are here. First the count is walked down to nought -- MSVC
// wrote `while (n) --n` out as a two-register loop at 0x004F30E0 and the like,
// which is what a destructor loop over something with nothing to destroy comes
// out as -- and that half is skipped when the count is not above nought. Then,
// if the elements pointer is not null, the block is handed back through slot 2
// of the table and all three words are cleared.
//
// The hand-back is a real virtual call: the table is reached with a second
// dereference (`mov edx,ds:0x914660`, then `call [edx+0x8]`), so the array
// itself goes in ecx, and the two words pushed are the block and how much it
// holds -- `push ecx` is the room and `push eax` the elements, so the room is
// the second argument.
//
// Nothing is answered: 0x004D1630 is the only caller.

namespace nfs::array {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

// Slot 2 of an array's table: give this block, which holds this many, back.
using ReleaseFn = void NFS_THISCALL(void* self, void* block, unsigned room);

inline void ReleaseOne(unsigned base) {
    int& count = Global<int>(base + 0x0cu);
    if (count > 0) {
        count = 0;
    }

    void*& elements = Global<void*>(base + 0x04u);
    if (elements != nullptr) {
        unsigned& room = Global<unsigned>(base + 0x08u);
        void* const self = ::nfs::OpaqueAt<void>(base);
        ReleaseFn* const* const table =
            *reinterpret_cast<ReleaseFn* const* const*>(self);
        table[2](self, elements, room);
        elements = nullptr;
        room = 0u;
        count = 0;
    }
}

}  // namespace

void ReleaseAllTables() {
    ReleaseOne(NFS_ADDR(::nfs::audio::EngineSoundPairRegistry()));
    ReleaseOne(NFS_ADDR(::nfs::audio::PlacedEngineSoundKeys()));
    ReleaseOne(NFS_ADDR(::nfs::audio::PickedEngineSoundKeys()));
    ReleaseOne(NFS_ADDR(::nfs::audio::AssignedSoundOwnerRegistry()));
}

}  // namespace nfs::array

NFS_BIND_CODE(0x004f30d0, nfs::array::ReleaseAllTables);
NFS_DIAGNOSTIC_CODE(0x004f30d0, nfs::array::ReleaseAllTables);
