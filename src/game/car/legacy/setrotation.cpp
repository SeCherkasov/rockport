#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// SetRotation, zPhysics.obj.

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

// 0x006710F0, 62 bytes. RigidBody::SetRotation from a 4x4 matrix: the
// matrix becomes a local quaternion (VU0_m4toquat 0x005D06A0, cdecl:
// matrix, out), the owner at this-0x18 takes it through its vtable slot
// +0x74 (thiscall, one word), and the whole matrix (16 words, `rep movs`)
// is copied to +0x70 of the state at [[this+0x18]]. Thiscall, `ret 0x4`.
using Rotate6710f0QuatFn = void(const void* matrix, float* quaternion);
using Rotate6710f0SetFn = void NFS_THISCALL(void* self, const float* q);

void NFS_THISCALL SetRotation_6710f0(void* self, const void* matrix) {
    float quaternion[4];
    ::nfs::CodeAt<Rotate6710f0QuatFn>(0x005d06a0u)(matrix, quaternion);
    unsigned char* const owner = static_cast<unsigned char*>(self) - 0x18;
    Slot<Rotate6710f0SetFn>(owner, 0x74)(owner, quaternion);
    unsigned char* const state =
        At<unsigned char*>(At<void*>(self, 0x18), 0x0);
    ::nfs::CopyWords(state + 0x70, matrix, 16u);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006710f0, nfs::car::SetRotation_6710f0);
NFS_DIAGNOSTIC_CODE(0x006710f0, nfs::car::SetRotation_6710f0);
