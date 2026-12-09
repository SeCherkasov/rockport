#include "core/field.h"
#include "game/math/vectors/vector_constants.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// CopyVector, zPhysics.obj.

namespace nfs::car {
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

// 0x0066B150, 90 bytes. Slot 14 of three vtables (0x008A9950 and
// kin): with an owner from slot +0x20, its slot +0x54 object's slot +0x28
// vector is copied into out; without one the zero vector 0x008A2FB4..+0x8
// is. The owner is asked twice, as the original does. thiscall,
// `ret 0x4`.
using CopyVector66b150GetFn = void* NFS_THISCALL(void* self);

void NFS_THISCALL CopyVector_66b150(void* self, unsigned* out) {
    if (Slot<CopyVector66b150GetFn>(self, 0x20)(self) == nullptr) {
        out[0] = ::nfs::math::vectorConstants.ZeroVectorBits(0);
        out[1] = ::nfs::math::vectorConstants.ZeroVectorBits(1);
        out[2] = ::nfs::math::vectorConstants.ZeroVectorBits(2);
        return;
    }
    void* const owner = Slot<CopyVector66b150GetFn>(self, 0x20)(self);
    void* const body = Slot<CopyVector66b150GetFn>(owner, 0x54)(owner);
    const unsigned* const vector = static_cast<const unsigned*>(
        Slot<CopyVector66b150GetFn>(body, 0x28)(body));
    out[0] = vector[0];
    out[1] = vector[1];
    out[2] = vector[2];
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0066b150, nfs::car::CopyVector_66b150);
NFS_DIAGNOSTIC_CODE(0x0066b150, nfs::car::CopyVector_66b150);

namespace nfs::car {

void NFS_THISCALL CopyVehicleVectorFromInterface(void* face, unsigned* output) {
    CopyVector_66b150(static_cast<char*>(face) - 0x60, output);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006726c0, nfs::car::CopyVehicleVectorFromInterface);
NFS_DIAGNOSTIC_CODE(0x006726c0, nfs::car::CopyVehicleVectorFromInterface);
