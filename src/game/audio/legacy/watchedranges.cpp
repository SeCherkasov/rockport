#include "game/audio/banks/message_bank_node_lists.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// Two entries of the flat stage-function tables at 0x0090BC40 and
// 0x0090BCB0 (their mapped neighbours are all in audio/): a range latch and
// a clamped push of a value into its watched cell.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00819995, 60 bytes (table 0x0090BCDC). When the value +0x14 differs
// from the last one pushed (+0x10), remembers it and pushes it clamped to
// [+0x8, +0xC] (signed; below the floor gives the floor, above the ceiling
// the ceiling) into the watched cell through 0x00831880. Answers 0. cdecl,
// bare `ret`.

int Push_819995(void* self) {
    const int current = At<int>(self, 0x14);
    if (At<int>(self, 0x10) == current) {
        return 0;
    }
    const int floor = At<int>(self, 0x8);
    const int ceiling = At<int>(self, 0xc);
    At<int>(self, 0x10) = current;
    int value;
    if (current < floor) {
        value = floor;
    } else if (current > ceiling) {
        value = ceiling;
    } else {
        value = current;
    }
    ::nfs::audio::MessageBankNodeLists::SetWatched(self, reinterpret_cast<const unsigned*>(&value));
    return 0;
}

// 0x00819B13, 54 bytes (table 0x0090BC68). Latches on the value +0x14:
// inside [+0x0, +0x4] (signed) with the latch +0x10 clear, sets the latch
// and the edge flag +0x11 and answers 1; inside [+0x0, +0x4] with the latch
// already set, clears the edge flag. Outside that range, the latch is
// released when the value is inside [+0x8, +0xC], and the edge flag is
// cleared either way. Answers 0 then. cdecl, bare `ret`.
int Latch_819b13(void* self) {
    const int value = At<int>(self, 0x14);
    if (value >= At<int>(self, 0x0) && value <= At<int>(self, 0x4)) {
        if (At<unsigned char>(self, 0x10) == 0) {
            At<unsigned char>(self, 0x10) = 1;
            At<unsigned char>(self, 0x11) = 1;
            return 1;
        }
    } else if (value >= At<int>(self, 0x8) && value <= At<int>(self, 0xc)) {
        At<unsigned char>(self, 0x10) = 0;
    }
    At<unsigned char>(self, 0x11) = 0;
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00819995, nfs::audio::Push_819995);
NFS_DIAGNOSTIC_CODE(0x00819995, nfs::audio::Push_819995);
NFS_BIND_CODE(0x00819b13, nfs::audio::Latch_819b13);
NFS_DIAGNOSTIC_CODE(0x00819b13, nfs::audio::Latch_819b13);
