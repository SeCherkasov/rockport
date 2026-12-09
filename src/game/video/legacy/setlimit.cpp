#include "game/video/decoder/vp6_decoder_routines.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep44 {
}  // namespace nfs::sweep44



// SetLimit, EA library unit 15.

namespace nfs::video {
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

// 0x00801D16, 46 bytes. Builds the decoder's limit from the step the
// quantiser table 0x009C67EC (a pointer) gives for the index at +0xC:
// through 0x00801CA1 (cdecl, two words) for versions 2 and up (signed jl at
// 0x00801D2D), else through the routine stored at 0x009C6A80 (same form).
// The answer goes to +0x38 and stays in eax. cdecl, ret.
using Limit801d16Fn = int(void* context, int step);

int SetLimit_801d16(void* context) {
    const int step =
        Global<const int*>(NFS_AT(bss_009C67EC))[At<int>(context, 0xc)];
    int limit;
    if (At<int>(context, 0x0) >= 2) {
        limit = ::nfs::CodeAt<Limit801d16Fn>(0x00801ca1u)(context, step);
    } else {
        limit = ::nfs::video::Vp6DecoderRoutines::Current().BuildLoopFilterLimitWord(context, step);
    }
    At<int>(context, 0x38) = limit;
    return limit;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00801d16, nfs::video::SetLimit_801d16);
NFS_DIAGNOSTIC_CODE(0x00801d16, nfs::video::SetLimit_801d16);
