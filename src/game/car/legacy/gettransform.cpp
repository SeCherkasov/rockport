#include "core/field.h"
#include "game/math/transforms/identity_transform.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/physics/physicsobject.h"
#include "core/original_data/shared/objects.h"

// GetTransform, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

namespace {

// Slot 0x40 of the physics object -- thiscall, one word: the orientation
// into a 4x4 matrix. Slot 0x20 -- thiscall, nothing: the position.
using Orient669520Fn = void NFS_THISCALL(void* self, void* matrix);
using Position669520Fn = const unsigned* NFS_THISCALL(void* self);

}  // namespace

// 0x00669520, 108 bytes. PhysicsObject::GetTransform: with no body at
// +0x4C the identity at 0x8A3028 (sixteen words); otherwise the body's
// orientation with its position and 1.0 in the last row. thiscall,
// `ret 0x4`.
void NFS_THISCALL GetTransform_669520(void* self, void* matrix) {
    // self is the subobject at +0x2C: this body is slot 25 of table
    // 0x008AA518, which the constructor 0x00686790 lays at +0x2C.
    auto* const physicsObject = reinterpret_cast<::nfs::car::PhysicsObject*>(
        static_cast<unsigned char*>(self) - 0x2c);
    void* const body = physicsObject->field_78;
    if (body == nullptr) {
        ::nfs::CopyWords(matrix, ::nfs::math::IdentityTransform(),
                         0x10u);
        return;
    }
    Slot<Orient669520Fn>(body, 0x40)(body, matrix);
    void* const again = physicsObject->field_78;
    const unsigned* const position =
        Slot<Position669520Fn>(again, 0x20)(again);
    const unsigned x = position[0];
    const unsigned y = position[1];
    const unsigned z = position[2];
    At<unsigned>(matrix, 0x30) = x;
    At<unsigned>(matrix, 0x34) = y;
    At<unsigned>(matrix, 0x38) = z;
    At<unsigned>(matrix, 0x3C) = 0x3F800000u;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00669520, nfs::car::GetTransform_669520);
NFS_DIAGNOSTIC_CODE(0x00669520, nfs::car::GetTransform_669520);

namespace nfs::car {

void NFS_THISCALL GetPhysicsTransformFromInterface(void* face, void* output) {
    GetTransform_669520(static_cast<char*>(face) - 0x0c, output);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00686b60, nfs::car::GetPhysicsTransformFromInterface);
NFS_DIAGNOSTIC_CODE(0x00686b60, nfs::car::GetPhysicsTransformFromInterface);
