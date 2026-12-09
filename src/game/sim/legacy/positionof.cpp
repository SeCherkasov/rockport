#include "core/hook.h"
#include "game/math/vectors/vector_constants.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// PositionOf, zSim.obj.

namespace nfs::sim {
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

}  // namespace

// 0x006E9EC0, 47 bytes, in two vtables. thiscall, `ret 0x4`. With an object
// at +0x28 the request goes to its slot +0x68 by a tail jump; without one
// the three words at 0x008A2FB4 are copied to the destination, which is also
// the answer.
void* NFS_THISCALL PositionOf_6e9ec0(void* self, void* out) {
    using PositionFn = void* NFS_THISCALL(void*, void*);
    void* const body = At<void*>(self, 0x28);
    if (body != nullptr) {
        return Slot<PositionFn>(body, 0x68)(body, out);
    }
    At<unsigned>(out, 0x0) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    At<unsigned>(out, 0x4) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    At<unsigned>(out, 0x8) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
    return out;
}

void* NFS_THISCALL PositionFromVehicleInterface(void* face, void* out) {
    return PositionOf_6e9ec0(static_cast<char*>(face) - 0x60, out);
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006e9ec0, nfs::sim::PositionOf_6e9ec0);
NFS_DIAGNOSTIC_CODE(0x006e9ec0, nfs::sim::PositionOf_6e9ec0);
NFS_BIND_CODE(0x006726a0, nfs::sim::PositionOf_6e9ec0);
NFS_DIAGNOSTIC_CODE(0x006726a0, nfs::sim::PositionOf_6e9ec0);

NFS_BIND_CODE(0x006726b0, nfs::sim::PositionFromVehicleInterface);
NFS_DIAGNOSTIC_CODE(0x006726b0, nfs::sim::PositionFromVehicleInterface);
