#include "game/math/geometry/bounds3.h"
#if defined(__i386__)
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#endif

namespace nfs::math {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
float LoadedFloat(float value) {
#if defined(__x86_64__)
    volatile double loaded=value;
    return static_cast<float>(loaded);
#else
    return value;
#endif
}
}

// A box grown to hold a point: the low corner at the front of the record and
// the high corner behind it. An unordered comparison replaces the field with
// the point on both sides, which is how a box that starts as a NaN ends up
// holding the first point it is given.
void Bounds3::ExpandToInclude(const float* point) {
    minimum[0] = LoadedFloat(minimum[0] < point[0] ? minimum[0] : point[0]);
    minimum[1] = LoadedFloat(minimum[1] < point[1] ? minimum[1] : point[1]);
    minimum[2] = LoadedFloat(minimum[2] < point[2] ? minimum[2] : point[2]);
    maximum[0] = LoadedFloat(maximum[0] > point[0] ? maximum[0] : point[0]);
    maximum[1] = LoadedFloat(maximum[1] > point[1] ? maximum[1] : point[1]);
    if (!(maximum[2] > point[2])) {
        reinterpret_cast<unsigned*>(maximum)[2] =
            reinterpret_cast<const unsigned*>(point)[2];
    }
}


// 0x006E0E30, 95 bytes. thiscall, `ret 4`, answers the box. The low corner
// is opened at 0x76453719 in each word and the high corner at 0xF6453719 --
// about 1e33 either way -- and each point of the vector (+0x04 first, +0x08
// last) is taken in by 0x006C93A0. The vector's two ends and the count
// between them (signed division by twelve) are read afresh on every turn.
#if defined(__i386__)
Bounds3* Bounds3::FitPointRange(void* points) {
    void* const self = this;
    ::nfs::StoreWord(self, 0x0u, 0x76453719u);
    ::nfs::StoreWord(self, 0x4u, 0x76453719u);
    ::nfs::StoreWord(self, 0x8u, 0x76453719u);
    ::nfs::StoreWord(self, 0xcu, 0xf6453719u);
    ::nfs::StoreWord(self, 0x10u, 0xf6453719u);
    ::nfs::StoreWord(self, 0x14u, 0xf6453719u);
    for (unsigned index = 0;; ++index) {
        unsigned char* const first = At<unsigned char*>(points, 0x4u);
        if (first == nullptr) {
            break;
        }
        const int count = static_cast<int>(
            At<unsigned char*>(points, 0x8u) - first) / 12;
        if (index >= static_cast<unsigned>(count)) {
            break;
        }
        ExpandToInclude(reinterpret_cast<const float*>(first + index * 12u));
    }
    return this;
}


#endif

Bounds3* Bounds3::FitPointRange(const float* first, const float* last) {
    const unsigned opening[6] = {0x76453719u,0x76453719u,0x76453719u,0xf6453719u,0xf6453719u,0xf6453719u};
    __builtin_memcpy(this, opening, sizeof opening);
    for (const float* point=first; point != last; point+=3) ExpandToInclude(point);
    return this;
}

#if defined(__i386__)
void NFS_THISCALL GrowBoxByPoint(float* self, const float* point) {
    reinterpret_cast<Bounds3*>(self)->ExpandToInclude(point);
}
}
namespace nfs::render {
void* NFS_THISCALL BoxAroundPoints_6e0e30(void* self, void* points) {
    return static_cast<::nfs::math::Bounds3*>(self)->FitPointRange(points);
}
}
NFS_BIND_CODE(0x006c93a0, nfs::math::GrowBoxByPoint);
NFS_DIAGNOSTIC_CODE(0x006c93a0, nfs::math::GrowBoxByPoint);
NFS_BIND_CODE(0x006e0e30, nfs::render::BoxAroundPoints_6e0e30);
NFS_DIAGNOSTIC_CODE(0x006e0e30, nfs::render::BoxAroundPoints_6e0e30);

#else
}
#endif
