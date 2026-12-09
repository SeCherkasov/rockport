#include "game/math/calculation.h"
#include "game/render/scene/frustum.h"
#include "core/field.h"
#include "core/fill.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/opaque.h"
#include "core/original.h"

// ClassifyBoxAgainstPlanes, zSim.obj.

namespace nfs::render {
namespace {

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The x87 keeps everything at stack width until a store rounds it.


}  // namespace


// 0x006C9680. A box against six planes, answering nothing (0), all of it (1),
// or some of it (2). The plane set is four floats a plane from +0x00, and
// beside them at +0x60 is a word a plane whose low three bits say which corner
// of the box lies furthest along that plane's normal -- bit one for x, bit two
// for y, bit four for z. The box is two corners: +0x00 and +0x0C.
//
// The far corner is tested first and a negative distance ends it: nothing of
// the box is on the near side of that plane. The near corner is tested only to
// tell "all" from "some", and the plane loop runs to the end either way.
int Frustum::ClassifyBox(const void* box) const {
    return math::WithPrecision([&]<class Real>() -> int {
    unsigned char touched = 0;
    for (unsigned plane = 0; plane < 6; ++plane) {
        const unsigned pick = signMasks[plane];
        const float alongX = planes[plane][0];
        const float alongY = planes[plane][1];
        const float alongZ = planes[plane][2];
        const float offset = planes[plane][3];

        const float farZ =
            (pick & 4u) != 0 ? At<float>(box, 0x08) : At<float>(box, 0x14);
        const float farY =
            (pick & 2u) != 0 ? At<float>(box, 0x04) : At<float>(box, 0x10);
        const float farX =
            (pick & 1u) != 0 ? At<float>(box, 0x00) : At<float>(box, 0x0c);
        const float nearZ =
            (pick & 4u) != 0 ? At<float>(box, 0x14) : At<float>(box, 0x08);
        const float nearY =
            (pick & 2u) != 0 ? At<float>(box, 0x10) : At<float>(box, 0x04);
        const float nearX =
            (pick & 1u) != 0 ? At<float>(box, 0x0c) : At<float>(box, 0x00);

        const Real outer = Real(farX) * alongX + Real(farZ) * alongZ +
                                Real(farY) * alongY + Real(offset);
        if (outer < Real(0)) {
            return 0;
        }
        const Real inner = Real(nearX) * alongX + Real(nearZ) * alongZ +
                                 Real(nearY) * alongY + Real(offset);
        if (inner < Real(0)) {
            touched = 1;
        }
    }
    return touched != 0 ? 2 : 1;
    });
}

int NFS_THISCALL ClassifyBoxAgainstPlanes_6c9680(void* self, const void* box) {
    return static_cast<Frustum*>(self)->ClassifyBox(box);
}

}  // namespace nfs::render

#if !defined(__x86_64__)
NFS_BIND_CODE(0x006c9680, nfs::render::ClassifyBoxAgainstPlanes_6c9680);
NFS_DIAGNOSTIC_CODE(0x006c9680, nfs::render::ClassifyBoxAgainstPlanes_6c9680);

#endif
