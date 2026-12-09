#include "game/net/sessions/online_manager_storage.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

// NearestStoredPosition, zWorld.obj.

namespace nfs::net {
unsigned AnyPending_78eba0();
}  // namespace nfs::net

namespace nfs::sweep41 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

template <class T>
T Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

// The x87 width the original works at between a store and its next use.
long double Wide(float value) { return value; }

// The original reaches the sine through the x87 instruction, not through a
// library call; geom4.cpp does the same and this is copied from it.
// The answer stays at the x87 width the instruction leaves it at: the
// original multiplies the result of `fsin` without storing it first.
// `fsqrt` for the same reason: the builtin would grow an errno path and a
// call into a library that is not there.
long double SquareRoot(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

}  // namespace

namespace {

// The plane distance from a point to one of the object's stored pairs. The
// vertical difference is squared first and the horizontal second, which is
// the order the original adds them in.
long double PlanarDistance(const float* point, const void* self,
                           unsigned offset) {
    const long double across = Wide(point[0]) - At<float>(self, offset);
    const long double along = Wide(point[1]) - At<float>(self, offset + 4);
    return SquareRoot(along * along + across * across);
}

}  // namespace

// 0x007404B0, thiscall, `ret 0x4`. The nearest of up to six stored positions
// to the point given, measured in the plane.
//
// Two of the six -- the pair at +0x70 and the pair at +0x80 -- are always
// considered. The other four come in only when the flag at 0x009B0FB9 or the
// pending count says so and the mode at +0x0C is above two; below five the
// pair at +0x90 and the pair at +0xA0 are used, at five and above the pair at
// +0xB0 and the pair at +0xC0 are added and all four are folded in.
//
// The answer is returned at the x87 width, not as a float. On the branch that
// takes the far pairs the original never stores the distance to +0xB0 to
// memory at all: it stays in the register through every comparison and can
// come out of the function as the answer. Declaring a float here would round
// it and the caller would see a different number.
long double NFS_THISCALL NearestStoredPosition(void* self, const float* point) {
    const float near0 =
        static_cast<float>(PlanarDistance(point, self, 0x70));
    const float near1 =
        static_cast<float>(PlanarDistance(point, self, 0x80));

    if ((NFS_OBJ(onlineManagerStorage, .field_19) != 0 ||
         (::nfs::net::AnyPending_78eba0() & 0xffu) != 0) &&
        At<int>(self, 0x0c) > 2) {
        const float mid0 =
            static_cast<float>(PlanarDistance(point, self, 0x90));
        const float mid1 =
            static_cast<float>(PlanarDistance(point, self, 0xa0));

        long double best;
        if (At<int>(self, 0x0c) >= 5) {
            const long double far0 = PlanarDistance(point, self, 0xb0);
            const float far1 =
                static_cast<float>(PlanarDistance(point, self, 0xc0));
            best = far0 < far1 ? far0 : Wide(far1);
            if (mid1 < best) {
                best = mid1;
            }
            if (mid0 < best) {
                best = mid0;
            }
        } else {
            best = mid0 < mid1 ? Wide(mid0) : Wide(mid1);
        }

        if (near1 < best) {
            best = near1;
        }
        if (near0 < best) {
            best = near0;
        }
        return best;
    }

    return near0 < near1 ? Wide(near0) : Wide(near1);
}

}  // namespace nfs::sweep41

NFS_BIND_CODE(0x007404b0, nfs::sweep41::NearestStoredPosition);
NFS_DIAGNOSTIC_CODE(0x007404b0, nfs::sweep41::NearestStoredPosition);
