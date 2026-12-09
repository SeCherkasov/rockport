#include "game/video/vp6/vp6_block_routines.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep44 {
void ResetGlobals_806637();
}  // namespace nfs::sweep44



// Small pieces of the VP6 decoder (EA library unit 15, the codec run
// 0x007FB0F9..0x008026AA): the version string, accessors of the decoder
// state, the 8x8 block copy kept in the routine table, and the routine
// setup. Belongs next to video/vp6.cpp and video/blockroutines.cpp.
// Bodies with no caller or reference left in the image are placed by
// that unit.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007FBBE1, 6 bytes. The decoder's version text, "6.1.0.5" at
// 0x008C3848. Cdecl, bare `ret`.
const char* Version_7fbbe1() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_008C3848));
}

// 0x007FBC8A, 25 bytes. For a zero `what` stores the word at +0x1A0 of
// the state into `*out`; any other `what` does nothing. eax is not
// written on that path, so nothing is answered. Cdecl, bare `ret`.
void Query_7fbc8a(void* state, unsigned what, unsigned* out) {
    if (what == 0) {
        *out = At<unsigned>(state, 0x1a0);
    }
}

// 0x007FC5B6, 14 bytes. The word at +0x244 of the state. Cdecl, bare
// `ret`.
unsigned Base_7fc5b6(void* state) {
    return At<unsigned>(state, 0x244);
}

// 0x007FC5C4 (+0x220) and 0x007FC5D8 (+0x224), 20 bytes each. The word at
// +0x244 plus the one at the offset. Cdecl, bare `ret`.
template <unsigned Offset>
unsigned BasePlus_7fc5c4(void* state) {
    return At<unsigned>(state, 0x244) + At<unsigned>(state, Offset);
}

// 0x007FD6FB, 36 bytes. Copies an 8x8 byte block: eight rows of two
// dwords from `src` to `dst`, both stepping by `stride`. eax leaves
// holding the source cursor past the eighth row. Stored as a routine at
// 0x009C680C by 0x0080673D. Cdecl, bare `ret`.
unsigned char* CopyBlock8_7fd6fb(unsigned char* src, unsigned char* dst,
                                 int stride) {
    const int delta = static_cast<int>(dst - src);
    int rows = 8;
    do {
        At<unsigned>(src + delta, 0x0) = At<unsigned>(src, 0x0);
        At<unsigned>(src + delta, 0x4) = At<unsigned>(src, 0x4);
        src += stride;
    } while (--rows != 0);
    return src;
}

// 0x007FD784, 10 bytes. Resets the decoder globals (0x00806637), then
// tail-jumps into the block-routine selection (0x0080673D). Cdecl, bare
// `ret` through the target.
void Setup_7fd784() {
    sweep44::ResetGlobals_806637();
    Vp6BlockRoutines::Select();
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fbbe1, nfs::video::Version_7fbbe1);
NFS_DIAGNOSTIC_CODE(0x007fbbe1, nfs::video::Version_7fbbe1);
NFS_BIND_CODE(0x007fbc8a, nfs::video::Query_7fbc8a);
NFS_DIAGNOSTIC_CODE(0x007fbc8a, nfs::video::Query_7fbc8a);
NFS_BIND_CODE(0x007fc5b6, nfs::video::Base_7fc5b6);
NFS_DIAGNOSTIC_CODE(0x007fc5b6, nfs::video::Base_7fc5b6);
NFS_BIND_CODE(0x007fc5c4, nfs::video::BasePlus_7fc5c4<0x220u>);
NFS_DIAGNOSTIC_CODE(0x007fc5c4, nfs::video::BasePlus_7fc5c4<0x220u>);
NFS_BIND_CODE(0x007fc5d8, nfs::video::BasePlus_7fc5c4<0x224u>);
NFS_DIAGNOSTIC_CODE(0x007fc5d8, nfs::video::BasePlus_7fc5c4<0x224u>);
NFS_BIND_CODE(0x007fd6fb, nfs::video::CopyBlock8_7fd6fb);
NFS_DIAGNOSTIC_CODE(0x007fd6fb, nfs::video::CopyBlock8_7fd6fb);
NFS_BIND_CODE(0x007fd784, nfs::video::Setup_7fd784);
NFS_DIAGNOSTIC_CODE(0x007fd784, nfs::video::Setup_7fd784);
