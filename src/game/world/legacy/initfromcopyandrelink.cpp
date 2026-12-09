#include "game/world/spatial/managed_grid_updates.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// InitFromCopyAndRelink, zWorld2.obj.

namespace nfs::world {
namespace {
// Existing math boundaries retain their numeric contracts. Grid membership is
// reconciled by ManagedGridUpdates after all bounds have been published.
using SquareRootFn = long double(float);                               // 0x005c5e80

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(self) +
                                       offset);
}

// `rep movsd` written as itself. Spelled as a loop or handed to
// __builtin_memcpy, GCC at -O3 turns the run into a call to memcpy -- a call
// the original does not make.
void CopyDwords(void* destination, const void* source, unsigned count) {
    void* to = destination;
    const void* from = source;
    unsigned left = count;
    __asm__ volatile("rep movsl"
                     : "+D"(to), "+S"(from), "+c"(left)
                     :
                     : "memory");
}

}  // namespace

// 0x00782F10. The same copy and the same seven fields as above, with three
// differences that matter.
//
// The four words at +0x30..+0x3C are saved before the copy and handed to
// 0x00782CB0 afterwards together with their new values -- the object is being
// moved, and whatever holds it has to be told where it was. The word at +0x18
// is saved and put back rather than taken from an argument. And the flag bits
// come from the object's OWN previous word at +0x10 rather than from the copied
// one: it is read before the copy, its bit 20 is set or cleared by the vertical
// scale of the source, and its low byte is dropped by the shift pair.
//
// Nothing reads eax after either call site, so the answer of 0x00782CB0 is not
// carried out of here.
void NFS_THISCALL InitFromCopyAndRelink_782f10(void* self, const void* source,
                                               const float* extent) {
    unsigned saved[4];
    saved[0] = At<unsigned>(self, 0x30);
    saved[1] = At<unsigned>(self, 0x34);
    saved[2] = At<unsigned>(self, 0x38);
    saved[3] = At<unsigned>(self, 0x3c);
    const unsigned kept_tag = At<unsigned>(self, 0x18);
    const unsigned previous = At<unsigned>(self, 0x10);

    CopyDwords(self, source, 16);

    unsigned flags = (At<unsigned>(self, 0x10) & 0xffffff1fu) | 0x10u;
    At<unsigned>(self, 0x10) = flags;

    unsigned upper = previous >> 8;
    // `test ah,5; jp` sets the bit on "less" only; an unordered compare clears
    // it, which is what `<` being false does for a NaN.
    if (At<float>(source, 0x14) < 0.999f) {
        upper |= 0x1000u;
    } else {
        upper &= 0xffffefffu;
    }

    At<float>(self, 0x14) =
        static_cast<float>(static_cast<long double>(extent[1]) + extent[1]);

    flags = ((flags & 0xf0u) | (upper << 8)) & 0xfffffff0u;
    At<unsigned>(self, 0x10) = flags;
    At<unsigned>(self, 0x18) = kept_tag;

    At<unsigned>(self, 0x30) = At<unsigned>(source, 0x30);
    At<unsigned>(self, 0x34) = At<unsigned>(source, 0x34);
    At<unsigned>(self, 0x38) = At<unsigned>(source, 0x38);

    const long double x = extent[0];
    const long double y = extent[1];
    const long double z = extent[2];
    const float sum = static_cast<float>(x * x + z * z + y * y);
    At<float>(self, 0x3c) = ::nfs::Named<SquareRootFn>(&::nfs::math::SquareRootRaw)(sum);

    At<float>(self, 0xc) =
        static_cast<float>(static_cast<long double>(extent[0]) + extent[0]);
    At<float>(self, 0x2c) =
        static_cast<float>(static_cast<long double>(extent[2]) + extent[2]);

    ManagedGridUpdates::RelocateElement(
        saved, static_cast<unsigned char*>(self) + 0x30, 1, self);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00782f10, nfs::world::InitFromCopyAndRelink_782f10);
NFS_DIAGNOSTIC_CODE(0x00782f10, nfs::world::InitFromCopyAndRelink_782f10);
