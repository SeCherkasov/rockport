#include "game/video/vp6/vp6_frame_decoder.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
}  // namespace nfs::video



// The VP6 quantiser object's refresh, reached from the frame header parser
// (video/vp6frameheader.cpp) with the object at the decoder's +0x13C.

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

// The inverse-map builder installed at 0x009C6A74 (0x00806A02, 0x00806A31
// or 0x007FD03B), cdecl, one word.
using RefreshInverseFn = void(void* state);

}  // namespace

// 0x007FD0EF, 46 bytes. When the word at +0x3C indexed by the quantiser
// +0x0 differs from +0x38, +0x38 takes the word +0x4, the inverse map is
// rebuilt through [0x009C6A74] and the dequant tables through 0x007FD063
// with `value`; all three words are popped together. Cdecl, bare `ret`.
void Refresh_7fd0ef(void* state, unsigned value) {
    const int index = At<int>(state, 0x0);
    if (At<int>(state, 0x3c + index * 4) == At<int>(state, 0x38)) {
        return;
    }
    At<int>(state, 0x38) = At<int>(state, 0x4);
    Global<RefreshInverseFn*>(NFS_AT(bss_009C6A74))(state);
    Vp6FrameDecoder::FillQuantizerScales(static_cast<Vp6QuantizerState*>(state), value);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fd0ef, nfs::video::Refresh_7fd0ef);
NFS_DIAGNOSTIC_CODE(0x007fd0ef, nfs::video::Refresh_7fd0ef);
