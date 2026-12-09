#include "core/fill.h"
#include "core/hook.h"
#include "core/preserve.h"
#include "game/egami/pixel_depth.h"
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

namespace nfs::egami {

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

// 0x007E9D50. The table at 0x008C1798 is bytes: 00 04 08 10 18 20 10 00 01 01
// 01 01 02 02 02 02 ... -- indexed by a format code held in a field, low byte
// only.
//
// The special case is reached when the field at +0x5c is zero and the field at
// +0x14 is 0x79, or whenever the field at +0x14 is 0x7b. Outside it the value
// carried into the multiply is the field at +0x5c itself, untouched -- that is
// what the fall-through of `jne 0x7e9da6` leaves in eax, not a zero.
int SizeOf_7e9d50(const void* self) {
    const unsigned format = At<unsigned>(self, 0x14);
    const int units = PixelDepth(At<unsigned>(self, 0x54));
    const int width = PixelDepth(format);

    int bits = At<int>(self, 0x5c);
    if ((bits == 0 && format == 0x79u) || format == 0x7bu) {
        if (width == 4) {
            bits = 0x10;
        } else if (width == 8) {
            bits = 0x100;   // xor eax,eax; setne al; dec eax; and eax,0x100
        } else {
            bits = 0;
        }
    }

    if (At<int>(self, 0x60) != 0) {
        return 0x20;
    }

    const int total =
        static_cast<int>(static_cast<unsigned>(bits) *
                         static_cast<unsigned>(units));
    return total / 8 + 0x20;
}

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

}  // namespace nfs::egami

NFS_BIND_CODE(0x007e9d50, nfs::egami::SizeOf_7e9d50);
NFS_DIAGNOSTIC_CODE(0x007e9d50, nfs::egami::SizeOf_7e9d50);
