#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math



// PlaceScatteredPoint, zWorld.obj.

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

// The x87 keeps everything at stack width until a store rounds it.
inline long double Wide(float value) { return value; }

}  // namespace


// 0x0074A490. One entry of a sixteen byte table filled with a point somewhere
// along the way from +0x3830 to +0x3840, then copied to a second entry.
//
// Two draws from the generator at 0x0045DA70 do the scattering: the first is
// scaled by the object's own +0x3870 and says how far along the direction to
// go, the second is scaled by ten and is multiplied into the three floats at
// +0x250 before being added on top. The direction is normalised in place by
// 0x0045F490, which the original calls with the same address for both its
// arguments.
//
// Which two entries is read from +0x298 and +0x29C, and the copy between them
// reads all three fields before writing any, so the two indices being equal
// costs nothing.
void NFS_THISCALL PlaceScatteredPoint_74a490(void* self, void* table) {
    using RandomFn = float(float);
    using NormaliseFn = void(float*, const float*);

    const float reach =
        ::nfs::CodeAt<RandomFn>(0x0045da70u)(At<float>(self, 0x3870));
    const float drift = ::nfs::CodeAt<RandomFn>(0x0045da70u)(10.0f);

    float toward[3];
    toward[0] = static_cast<float>(Wide(At<float>(self, 0x3840)) -
                                   At<float>(self, 0x3830));
    toward[1] = static_cast<float>(Wide(At<float>(self, 0x3844)) -
                                   At<float>(self, 0x3834));
    toward[2] = static_cast<float>(Wide(At<float>(self, 0x3848)) -
                                   At<float>(self, 0x3838));
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(toward, toward);

    // The x term of the drift never leaves the register; the other two go
    // through slots and are rounded there.
    const long double driftX = Wide(drift) * At<float>(self, 0x250);
    const float driftY = static_cast<float>(Wide(drift) * At<float>(self, 0x254));
    const float driftZ = static_cast<float>(Wide(drift) * At<float>(self, 0x258));

    const float placedX = static_cast<float>(Wide(toward[0]) * reach +
                                             At<float>(self, 0x3830));
    const float placedY = static_cast<float>(Wide(toward[1]) * reach +
                                             At<float>(self, 0x3834));
    const float stepZ = static_cast<float>(Wide(toward[2]) * reach);
    const float placedZ =
        static_cast<float>(Wide(stepZ) + At<float>(self, 0x3838));

    unsigned char* const slot =
        static_cast<unsigned char*>(table) + 16u * At<unsigned>(self, 0x298);
    ::nfs::StoreWord(slot, 0x08,
                     static_cast<float>(Wide(placedZ) + driftZ));
    At<float>(slot, 0x00) = static_cast<float>(driftX + placedX);
    At<float>(slot, 0x04) = static_cast<float>(Wide(placedY) + driftY);

    unsigned carried;
    __builtin_memcpy(&carried, slot, sizeof carried);
    const float carriedY = At<float>(slot, 0x04);
    const float carriedZ = At<float>(slot, 0x08);
    unsigned char* const other =
        static_cast<unsigned char*>(table) + 16u * At<unsigned>(self, 0x29c);
    At<float>(other, 0x04) = carriedY;
    ::nfs::StoreWord(other, 0x00, carried);
    At<float>(other, 0x08) = carriedZ;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0074a490, nfs::math::PlaceScatteredPoint_74a490);
NFS_DIAGNOSTIC_CODE(0x0074a490, nfs::math::PlaceScatteredPoint_74a490);
