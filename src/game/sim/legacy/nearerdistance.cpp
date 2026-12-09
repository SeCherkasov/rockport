#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// NearerDistance, zSim.obj.

namespace nfs::sim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006ECE90, 137 bytes, called by Sim::DistanceToCamera. thiscall,
// `ret 0x4`. The distance from the point to the position at +0x64, scaled
// by +0x70 and rounded, against the plain distance to the position at +0x74;
// the scaled one is the answer only when it is the smaller (mask 0x5 with
// `jp`), and the other comes back at the width 0x005C5E80's `fsqrt` left it.
// The squares are summed z, x, y the first time and z, y, x the second, as
// the original stacks them, and each sum is rounded to float on its way to
// the root.
long double NFS_THISCALL NearerDistance_6ece90(void* self,
                                               const float* point) {
    using RootFn = long double(float);
    const long double fx = static_cast<long double>(point[0]) -
                           At<float>(self, 0x64);
    const long double fy = static_cast<long double>(point[1]) -
                           At<float>(self, 0x68);
    const long double fz = static_cast<long double>(point[2]) -
                           At<float>(self, 0x6c);
    volatile float firstSquared = fz * fz + fx * fx + fy * fy;
    volatile float scaled =
        ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(firstSquared) *
        At<float>(self, 0x70);
    const long double sx = static_cast<long double>(point[0]) -
                           At<float>(self, 0x74);
    const long double sy = static_cast<long double>(point[1]) -
                           At<float>(self, 0x78);
    const long double sz = static_cast<long double>(point[2]) -
                           At<float>(self, 0x7c);
    volatile float secondSquared = sz * sz + sy * sy + sx * sx;
    const long double plain =
        ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(secondSquared);
    const float nearer = scaled;
    if (nearer < plain) {
        return nearer;
    }
    return plain;
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006ece90, nfs::sim::NearerDistance_6ece90);
NFS_DIAGNOSTIC_CODE(0x006ece90, nfs::sim::NearerDistance_6ece90);
