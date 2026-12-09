#include "game/video/decoder/vp6_decoder_routines.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/vp6/vp6_frame_filter_tables.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
}  // namespace nfs::video



// The VP6 loop filter's response table for the current quantiser: the
// builder 0x00803E34 (BuildFilterTable_803e34) or the routine the decoder
// installed at 0x009C6A84 (video/decoderroutines.cpp).

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00803E34 and the routine at 0x009C6A84: cdecl, two words (the
// context, the limit), answer the table centre.
using ResponseTableFn = int*(void* context, int limit);

}  // namespace

// 0x00803EA9, 47 bytes. The limit is the word the pointer at 0x009C67E0
// holds for the quantiser +0xC. With the version word +0x0 at least 2
// (signed) the table is built by 0x00803E34, below that by the routine
// at 0x009C6A84; the answer goes to +0x30 and is returned. Cdecl, bare
// `ret`.
int* SelectResponse_803ea9(void* context) {
    const int limit =
        FrameFilterTables().selectedEdgeLimits[At<int>(context, 0xc)];
    int* table;
    if (At<int>(context, 0x0) >= 2) {
        table = ::nfs::CodeAt<ResponseTableFn>(0x00803e34u)(context, limit);
    } else {
        table = ::nfs::video::Vp6DecoderRoutines::Current().responseTable(context, limit);
    }
    At<int*>(context, 0x30) = table;
    return table;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00803ea9, nfs::video::SelectResponse_803ea9);
NFS_DIAGNOSTIC_CODE(0x00803ea9, nfs::video::SelectResponse_803ea9);
