#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"


// Destructor, InitFromCopy, zWorld2.obj.


namespace nfs::world {
namespace {
// Every call the originals make is written as `CodeAt` on the address they
// call, and never as the name of our own body at it. Four of the five below
// are ours already -- three in src/game/math, one in this very file -- and
// calling any of them by name would be a different thing: an address the
// module has yielded to a neighbouring plugin runs the neighbour's code, and
// only a call through the address follows it there. The fifth is still the
// game's, and the spelling does not have to change on the day it stops being.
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

// 0x007701D0. Sixty-four bytes copied over the object, then seven fields put
// back from the arguments. The word at +0x10 is written twice on the way -- the
// original stores it, masks the stored value again and stores it a second time
// -- and both stores are kept here because the intermediate value is what the
// second one is built from.
//
// The three doubled fields at +0xC, +0x14 and +0x2C are the argument vector
// scaled by two, and +0x3C is the length of that same vector -- a bounding
// sphere written beside the box it came from. The sum of squares is taken in
// the order x*x + z*z + y*y, which is not the order anybody would write by
// hand and is exactly why it is written out here.
void* NFS_THISCALL InitFromCopy_7701d0(void* self, const void* source,
                                       const float* extent, unsigned tag,
                                       unsigned kind) {
    CopyDwords(self, source, 16);

    unsigned flags = (At<unsigned>(self, 0x10) & 0xffffff1fu) | 0x10u;
    At<unsigned>(self, 0x10) = flags;
    flags = ((flags & 0xf0u) | (kind << 8)) & 0xfffffff0u;
    At<unsigned>(self, 0x10) = flags;

    At<float>(self, 0x14) =
        static_cast<float>(static_cast<long double>(extent[1]) + extent[1]);
    At<unsigned>(self, 0x18) = tag;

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
    return self;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007701d0, nfs::world::InitFromCopy_7701d0);
NFS_DIAGNOSTIC_CODE(0x007701d0, nfs::world::InitFromCopy_7701d0);
