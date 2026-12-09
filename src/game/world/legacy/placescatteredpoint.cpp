#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math



// PlaceScatteredPointLowered, zWorld.obj.

namespace nfs::world {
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


// 0x0074A320. The same scattering as PlaceScatteredPoint_74A490, with one draw
// more and one subtraction more.
//
// Three numbers come out of 0x0045DA70 here rather than two: the reach along
// the direction, a drop scaled by the global float at 0x009031F0, and the
// tenfold drift. The point is built exactly as in the neighbour, written into
// the entry, and only then is the drop taken off its third field -- read back
// from the entry, so what it is taken off is the rounded value and not the one
// still in the register.
void NFS_THISCALL PlaceScatteredPointLowered_74a320(void* self, void* table) {
    using RandomFn = float(float);
    using NormaliseFn = void(float*, const float*);

    const float reach =
        ::nfs::CodeAt<RandomFn>(0x0045da70u)(At<float>(self, 0x3870));
    const float drop = ::nfs::CodeAt<RandomFn>(0x0045da70u)(Constant(NFS_AT_INT(data_009031F0)));
    const float drift = ::nfs::CodeAt<RandomFn>(0x0045da70u)(10.0f);

    float toward[3];
    toward[0] = static_cast<float>(Wide(At<float>(self, 0x3840)) -
                                   At<float>(self, 0x3830));
    toward[1] = static_cast<float>(Wide(At<float>(self, 0x3844)) -
                                   At<float>(self, 0x3834));
    toward[2] = static_cast<float>(Wide(At<float>(self, 0x3848)) -
                                   At<float>(self, 0x3838));
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(toward, toward);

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

    At<float>(slot, 0x08) =
        static_cast<float>(Wide(At<float>(slot, 0x08)) - drop);

    const float carriedY = At<float>(slot, 0x04);
    unsigned carried;
    __builtin_memcpy(&carried, slot, sizeof carried);
    const float carriedZ = At<float>(slot, 0x08);
    unsigned char* const other =
        static_cast<unsigned char*>(table) + 16u * At<unsigned>(self, 0x29c);
    ::nfs::StoreWord(other, 0x00, carried);
    At<float>(other, 0x04) = carriedY;
    At<float>(other, 0x08) = carriedZ;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0074a320, nfs::world::PlaceScatteredPointLowered_74a320);
NFS_DIAGNOSTIC_CODE(0x0074a320, nfs::world::PlaceScatteredPointLowered_74a320);
