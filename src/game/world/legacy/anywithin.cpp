#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/sim/object_index_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

// AnyWithin, zCamera.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using Ready4744b0Fn = bool NFS_THISCALL(void* self);
using Position4744b0Fn = const float* NFS_THISCALL(void* self);

}  // namespace

// 0x004744B0, 173 bytes. Whether any live anchor (non-null, slot 0x88
// true) of the list [0x0092CE9C] (count [0x0092CEA4], both reread each
// step) has its position (slot 0x0C) within 0x00894D58 of the point at
// +0x20 of the argument, the position taken as (-x, z, y) against the
// point's (+0x20, +0x24, +0x28): a = z - p0 and b = -x - p1 rounded by their
// fstp, c = y - p2 wide, sqrt(c*c + b*b + a*a) strictly below the limit
// (`test ah,0x5; jnp` at 0x00474534). Cdecl, `ret`.
bool AnyWithin_4744b0(const void* place) {
    const unsigned char* const point = static_cast<const unsigned char*>(place);
    for (void** entry = Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u)));
         entry != Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u))) + Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(4u)));
         ++entry) {
        void* const anchor = *entry;
        if (anchor == nullptr) {
            continue;
        }
        if (!Slot<Ready4744b0Fn>(anchor, 0x88)(anchor)) {
            continue;
        }
        const float* const position =
            Slot<Position4744b0Fn>(anchor, 0xc)(anchor);
        const long double x = position[0];
        const long double y = position[1];
        const long double z = position[2];
        volatile float a = z - *reinterpret_cast<const float*>(point + 0x20);
        volatile float b = -x - *reinterpret_cast<const float*>(point + 0x24);
        const long double c = y - *reinterpret_cast<const float*>(point + 0x28);
        const long double distance = ::nfs::SquareRoot(
            c * c + static_cast<long double>(b) * b +
            static_cast<long double>(a) * a);
        if (distance < Global<const float>(NFS_AT(sharedFloatThirty))) {
            return true;
        }
    }
    return false;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x004744b0, nfs::world::AnyWithin_4744b0);
NFS_DIAGNOSTIC_CODE(0x004744b0, nfs::world::AnyWithin_4744b0);
