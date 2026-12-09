#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/video/original_data/objects.h"

// Belongs next to video/blenddispatch.cpp, whose FlipTables_7f94cc thunk
// reaches this body by address: the three colour tables put into the word
// order the blend is about to use.

namespace nfs::video {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The two neighbouring 16-bit words at `first` and `second` exchanged.
inline void Exchange(unsigned short* first, unsigned short* second,
                     unsigned offset) {
    unsigned short* const a = reinterpret_cast<unsigned short*>(
        reinterpret_cast<unsigned char*>(first) + offset);
    unsigned short* const b = reinterpret_cast<unsigned short*>(
        reinterpret_cast<unsigned char*>(second) + offset);
    const unsigned short held = *a;
    *a = *b;
    *b = held;
}

// 0x007F94CC, 103 bytes. The order wanted arrives in edi (`cmp
// ds:0x9bfe18,edi` is the first instruction, edi never written); nothing on
// the stack, bare `ret`.
//
// 0x007F94CC..0x007F94D2: the order already in force (0x009BFE18) leaves
//   everything alone.
// 0x007F94D5..0x007F9528: in each of the tables at 0x00908648, 0x00908E48
//   and 0x00909648 the two words at the head of every 8-byte entry are
//   exchanged, for the entries starting below 0x7F8 -- the last entry of
//   each table is not touched.
// 0x007F952B: the new order recorded.
void FlipTables_7f94ccBody(int wanted) {
    if (Global<int>(NFS_AT(bss_009BFE18)) == wanted) {
        return;
    }
    unsigned short* const first = ::nfs::OpaqueAt<unsigned short>(NFS_AT(data_00908648));
    unsigned short* const firstNext =
        ::nfs::OpaqueAt<unsigned short>(NFS_AT(data_00908648, 0x2));
    unsigned short* const second =
        ::nfs::OpaqueAt<unsigned short>(NFS_AT(data_00908E48));
    unsigned short* const secondNext =
        ::nfs::OpaqueAt<unsigned short>(NFS_AT(data_00908E48, 0x2));
    unsigned short* const third = ::nfs::OpaqueAt<unsigned short>(NFS_AT(data_00909648));
    unsigned short* const thirdNext =
        ::nfs::OpaqueAt<unsigned short>(NFS_AT(data_00909648, 0x2));
    for (unsigned offset = 0; offset < 0x7f8u; offset += 8u) {
        Exchange(first, firstNext, offset);
        Exchange(second, secondNext, offset);
        Exchange(third, thirdNext, offset);
    }
    Global<int>(NFS_AT(bss_009BFE18)) = wanted;
}

}  // namespace

NFS_TAKE_EDI_CDECL_R(0, void, FlipTables_7f94cc, (), FlipTables_7f94ccBody)

}  // namespace nfs::video

NFS_BIND_CODE(0x007f94cc, nfs::video::FlipTables_7f94cc);
NFS_DIAGNOSTIC_CODE(0x007f94cc, nfs::video::FlipTables_7f94cc);
