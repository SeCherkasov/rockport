#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/render/scene/frustum.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// CollectSweepHits, zSim.obj.

namespace nfs::math {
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

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The x87 keeps everything at stack width until a store rounds it.
inline long double Wide(float value) { return value; }

}  // namespace


// 0x006C9570. Six parts of one object swept against a sphere, and every place
// the sweep touches handed on for a second look.
//
// The first loop walks the six sixteen byte parts from the object's own base
// and asks 0x006C9440 for two distances along the ray; each is kept only when
// it is not negative, so the tally is anything from none to twelve. The
// original writes those two distances into its own caller's argument slots --
// the arguments have already been read into registers by then, and MSVC treats
// the slots as scratch -- which is a local here and changes nothing.
//
// The second loop turns each distance into a point and calls 0x006C9510 with
// it, keeping the running or of what that answers. The fourth float of the
// probe is the sphere's radius widened by a tenth.
//
// The rounding is not symmetric and is transcribed as it stands: x keeps the
// product of distance and direction at register width and adds the centre to
// it, while y and z round the product through a slot first.
unsigned char NFS_THISCALL CollectSweepHits_6c9570(void* self, void* sphere,
                                                   void* direction) {
    using RootsFn = unsigned char(float*, float*, void*, void*, void*);
    using ProbeFn = unsigned char NFS_THISCALL(void*, const float*);

    float hits[12];
    int count = 0;
    auto* part = static_cast<::nfs::render::Frustum::Plane*>(self);
    for (int left = 6; left != 0; --left) {
        float nearHit;
        float farHit;
        if (::nfs::CodeAt<RootsFn>(0x006c9440u)(&nearHit, &farHit, part, sphere,
                                               direction) != 0) {
            if (nearHit >= Constant(NFS_AT_INT(sharedFloatZero))) {
                hits[count++] = nearHit;
            }
            if (farHit >= Constant(NFS_AT_INT(sharedFloatZero))) {
                hits[count++] = farHit;
            }
        }
        ++part;
    }

    unsigned char touched = 0;
    for (int i = 0; i < count; ++i) {
        // WidescreenFix 0x006C9653: retain shadows at the widened frustum edge.
        const float wide =
            static_cast<float>(Wide(At<float>(sphere, 0x0c)) *
                               10.0f);
        const float hit = hits[i];
        float probe[4];
        probe[0] = static_cast<float>(Wide(hit) * At<float>(direction, 0x00) +
                                      At<float>(sphere, 0x00));
        probe[1] = static_cast<float>(
            Wide(At<float>(sphere, 0x04)) +
            static_cast<float>(Wide(hit) * At<float>(direction, 0x04)));
        probe[2] = static_cast<float>(
            Wide(At<float>(sphere, 0x08)) +
            static_cast<float>(Wide(hit) * At<float>(direction, 0x08)));
        probe[3] = wide;
        touched |= ::nfs::CodeAt<ProbeFn>(0x006c9510u)(self, probe);
    }
    return touched;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006c9570, nfs::math::CollectSweepHits_6c9570);
NFS_DIAGNOSTIC_CODE(0x006c9570, nfs::math::CollectSweepHits_6c9570);
