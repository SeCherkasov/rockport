#include "game/car/physics/object_collision.h"
#include "game/math/vectors/vector_constants.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {

// Original 0x0068A2D0: ECX is the 0x80-byte collision-info storage; full
// self is returned in EAX, with no stack arguments. Every triple is copied
// as raw words, and the second block preserves its high three flag bytes.
// The source triple is read for each block in its original order.
__attribute__((force_align_arg_pointer))
ObjectCollisionInfo* NFS_THISCALL ObjectCollisionInfo::Initialize(void* self) {
    unsigned char* const base = static_cast<unsigned char*>(self);

    for (unsigned slot = 0; slot < 8u; ++slot) {
        unsigned* const block =
            reinterpret_cast<unsigned*>(base + slot * 0x10u);
        block[0] = ::nfs::math::vectorConstants.ZeroVectorBits(0);
        block[1] = ::nfs::math::vectorConstants.ZeroVectorBits(1);
        block[2] = ::nfs::math::vectorConstants.ZeroVectorBits(2);
        if (slot == 1u) {
            block[3] &= 0xffffff00u;
        } else {
            block[3] = 0;
        }
    }
    return static_cast<ObjectCollisionInfo*>(self);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068a2d0, nfs::car::ObjectCollisionInfo::Initialize);
NFS_DIAGNOSTIC_CODE(0x0068a2d0, nfs::car::ObjectCollisionInfo::Initialize);
