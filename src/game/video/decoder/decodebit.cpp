#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "platform/win32/collidewatch.h"

namespace nfs::b17 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b17

namespace nfs::math {

// ========================================================== math ====

using nfs::b17::At;

}  // namespace nfs::math

namespace nfs::stl {

// =========================================================== stl ====

using nfs::b17::At;

}  // namespace nfs::stl

namespace nfs::video {

// ======================================================= unknown ====

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

// 0x00806F24, 7 callers. cdecl, `leave` + plain `ret`.
//
// One step of a range decoder. The range at +4 lives in 0x80..0xFF and the
// code at +8 is a full dword whose live window is the top byte -- which is why
// the bound is compared shifted left by 24 (`c1 e3 18`) but subtracted from
// the range unshifted.
//
// The bit counter at +0xC is stored back ONLY when normalisation ran; when it
// did not, the original leaves the field alone and so do we.
int DecodeBit_806f24(void* coder, unsigned probability) {
    unsigned bits = At<unsigned>(coder, 0xc);
    unsigned range = At<unsigned>(coder, 4);
    unsigned code = At<unsigned>(coder, 8);

    const unsigned bound = (((range - 1u) * probability) >> 8) + 1u;
    const unsigned split = bound << 24;

    int bit = 0;
    unsigned next = bound;
    if (code >= split) {
        next = range - bound;
        code -= split;
        bit = 1;
    }
    range = next;

    if (range < 0x80u) {
        do {
            range += range;
            code += code;
            if (--bits == 0u) {
                const unsigned position = At<unsigned>(coder, 0x10);
                code |= At<const unsigned char*>(coder, 0x14)[position];
                At<unsigned>(coder, 0x10) = position + 1u;
                bits = 8u;
            }
        } while (range < 0x80u);
        At<unsigned>(coder, 0xc) = bits;
    }

    At<unsigned>(coder, 8) = code;
    At<unsigned>(coder, 4) = range;
    return bit;
}

using nfs::b17::At;

using nfs::b17::At;

}  // namespace nfs::video

NFS_BIND_CODE(0x00806f24, nfs::video::DecodeBit_806f24);
NFS_DIAGNOSTIC_CODE(0x00806f24, nfs::video::DecodeBit_806f24);
