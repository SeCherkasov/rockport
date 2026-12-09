#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



// InverseTensor, zCamera.obj.

namespace nfs::camera {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00486FB0, 72 bytes. Builds the inertia tensor {+0x80 * +0xBC,
// +0x84 * +0xC0, +0x88 * +0xC4} on the frame (each product rounded) and
// asks it for the inverse world tensor (0x00486BD0, thiscall on the
// 12-byte tensor, `ret 0x8`: this object, then `out`). Thiscall, one
// stack word, `ret 0x4`.
using Inverse486fb0Fn = void NFS_THISCALL(float* tensor, void* body,
                                          void* out);

void NFS_THISCALL InverseTensor_486fb0(void* self, void* out) {
    float tensor[3];
    tensor[0] = At<float>(self, 0x80u) * At<float>(self, 0xbcu);
    tensor[1] = At<float>(self, 0x84u) * At<float>(self, 0xc0u);
    tensor[2] = At<float>(self, 0x88u) * At<float>(self, 0xc4u);
    ::nfs::CodeAt<Inverse486fb0Fn>(0x00486bd0u)(tensor, self, out);
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x00486FB0, nfs::camera::InverseTensor_486fb0);
NFS_DIAGNOSTIC_CODE(0x00486FB0, nfs::camera::InverseTensor_486fb0);
