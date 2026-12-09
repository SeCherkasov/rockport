#include "game/egami/image_descriptor.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// SubmitSurfaceDescriptor, zSim.obj.

namespace nfs::egami {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x007EB150 -- cdecl, one argument, `ret`.
using MapFormatFn = unsigned(int code);
// 0x007EADA0 -- cdecl, two arguments, `ret`.
using SubmitDescriptorFn = void*(void* descriptor, int slot);

}  // namespace

// ---------------------------------------------------------------------------
// 0x006CADE0 -- fill the 0xC0-byte surface descriptor from eight arguments and
// hand it to the device.
//
// cdecl, eight arguments, `ret`. 0x007E9B30 builds the descriptor in place;
// everything after it is a store into a field of it:
//
//     +0x04   flags, starting at 2 and gaining 4, 0x20 and 0x80 as the
//             optional arguments turn out to be positive
//     +0x14   0x007EB150 of the third argument
//     +0x18   the first argument
//     +0x1C   the second argument
//     +0x28   the fifth argument
//     +0x54   0x007EB150 of the fourth argument, only when it is positive
//     +0x5C   1 << the fourth argument, same condition
//     +0x84   the eighth argument, when positive
//     +0x90   the seventh argument, when positive
//
// The seventh and eighth are tested one after the other with the same shape,
// and each sets its own flag bit -- so this is one pair of optional extents,
// not one value read twice.
//
// The descriptor is the whole of the original's frame: `sub esp,0xc0` and one
// saved register, and the last `add esp,0xc8` takes back the frame and the two
// words of the final call together.
// ---------------------------------------------------------------------------
void SubmitSurfaceDescriptor_6cade0(int width, int height, int format,
                                    int levels, int pool, int slot, int extra_a,
                                    int extra_b) {
    ImageDescriptor descriptor;
    descriptor.Reset();

    MapFormatFn* const map = ::nfs::CodeAt<MapFormatFn>(0x007eb150u);
    At<unsigned>(&descriptor, 0x04) = 2u;
    At<unsigned>(&descriptor, 0x14) = map(format);
    At<int>(&descriptor, 0x18) = width;
    At<int>(&descriptor, 0x1c) = height;
    At<int>(&descriptor, 0x28) = pool;

    if (levels > 0) {
        At<unsigned>(&descriptor, 0x04) |= 4u;
        At<unsigned>(&descriptor, 0x54) = map(levels);
        At<unsigned>(&descriptor, 0x5c) = 1u << (static_cast<unsigned>(levels) & 31u);
    }
    if (extra_a > 0) {
        At<unsigned>(&descriptor, 0x04) |= 0x20u;
        At<int>(&descriptor, 0x90) = extra_a;
    }
    if (extra_b > 0) {
        At<unsigned>(&descriptor, 0x04) |= 0x80u;
        At<int>(&descriptor, 0x84) = extra_b;
    }
    ::nfs::CodeAt<SubmitDescriptorFn>(0x007eada0u)(&descriptor, slot);
}

}  // namespace nfs::egami

NFS_BIND_CODE(0x006cade0, nfs::egami::SubmitSurfaceDescriptor_6cade0);
NFS_DIAGNOSTIC_CODE(0x006cade0, nfs::egami::SubmitSurfaceDescriptor_6cade0);
